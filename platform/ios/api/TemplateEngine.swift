import Foundation
import UIKit

@_implementationOnly import CxxStdlib
@_implementationOnly import TemplateXCore

private final class Callbacks: NSObject {
    var onAction: ((TemplateActionEvent) -> Void)?
    var handlers: [String: (TemplateActionEvent) -> Void] = [:]
    var onSnapshot: ((TemplateRenderSnapshot) -> Void)?
    var onBatch: (([RenderOperation]) throws -> Void)?
    var onNativeBatch: ((UnsafeBufferPointer<TXAppleOp>, UnsafeBufferPointer<TXAppleValue>) throws -> Void)?
    var onFailure: (() -> Void)?
    var onError: ((String) -> Void)?
    var closed = false
    private var frameTasks: [() -> Void] = []

    private var waitingLists = Set<String>()
    private var immediateScheduled = false
    private(set) var urgentFlushCount = 0

    func setVisibleWindowMiss(_ id: String, missing: Bool) {
        if missing { waitingLists.insert(id) } else { waitingLists.remove(id) }
        if !frameTasks.isEmpty { expediteIfNeeded() }
    }

    private func expediteIfNeeded() {
        guard !waitingLists.isEmpty, !immediateScheduled else { return }
        immediateScheduled = true
        DispatchQueue.main.async {
            self.immediateScheduled = false
            if !self.waitingLists.isEmpty && !self.frameTasks.isEmpty {
                self.urgentFlushCount += 1
                self.flush()
            }
        }
    }

    func scheduleFrame(_ task: @escaping () -> Void) {
        precondition(Thread.isMainThread)
        frameTasks.append(task)
        if !waitingLists.isEmpty {
            // scheduleFrame runs on the UI task runner after Core submits the batch.
            urgentFlushCount += 1
            flush()
            return
        }
        guard frameTasks.count == 1 else { return }
        // Drain all ready mutations together before UIKit commits this run-loop turn.
        // Common modes include tracking while the user drags the collection view.
        let loop = CFRunLoopGetMain()
        let observer = CFRunLoopObserverCreateWithHandler(
            nil, CFRunLoopActivity.beforeWaiting.rawValue, false, 0
        ) { _, _ in self.flush() }
        CFRunLoopAddObserver(loop, observer, .commonModes)
        CFRunLoopWakeUp(loop)
    }

    private func flush() {
        let tasks = frameTasks
        frameTasks.removeAll()
        for task in tasks {
            task()
        }
    }

    func commit(_ snapshot: String, error: String) {
        precondition(Thread.isMainThread)
        guard !closed else { return }
        if let data = snapshot.data(using: .utf8),
            let value = try? JSONDecoder().decode(TemplateRenderSnapshot.self, from: data)
        {
            onSnapshot?(value)
        } else if let data = snapshot.data(using: .utf8),
            let failure = try? JSONSerialization.jsonObject(with: data) as? [String: String]
        {
            onError?(failure["error"] ?? "布局失败")
        } else {
            onError?("布局结果无法解析")
        }
        _ = error
    }

    func applyBatch(_ operations: UnsafeBufferPointer<TXAppleOp>, values: UnsafeBufferPointer<TXAppleValue>) -> Bool {
        precondition(Thread.isMainThread)
        guard !closed else { return false }
        do {
            try onNativeBatch?(operations, values)
            if !closed, let onBatch { try onBatch(NativeBatch.operations(operations, values: values)) }
            return !closed
        } catch {
            let report = onError
            onFailure?()
            report?(error.localizedDescription)
            return false
        }
    }

    func actions(_ json: String) {
        precondition(Thread.isMainThread)
        struct Batch: Decodable { let actions: [TemplateActionEvent] }
        do {
            for action in try JSONDecoder().decode(Batch.self, from: Data(json.utf8)).actions {
                guard !closed else { return }
                onAction?(action)
                if !closed { handlers[action.type]?(action) }
            }
        } catch { onError?(error.localizedDescription) }
    }

    func operation(_ error: String, terminal: Bool = false) {
        precondition(Thread.isMainThread)
        if !closed && !error.isEmpty {
            let report = onError
            if terminal { onFailure?() }
            if let data = error.data(using: .utf8),
                let failure = try? JSONSerialization.jsonObject(with: data) as? [String: String]
            {
                report?(failure["error"] ?? error)
            } else {
                report?(error)
            }
        }
    }
}

@MainActor
public final class TemplateEngine {
    private let callbacks = Callbacks()
    private var runtime: UnsafeMutableRawPointer?
    private var themeObserver: UUID?
    public var isClosed: Bool { runtime == nil }

    public var onAction: ((TemplateActionEvent) -> Void)? {
        get { callbacks.onAction }
        set { callbacks.onAction = newValue }
    }
    public func registerActionHandler(_ type: String, handler: @escaping (TemplateActionEvent) -> Void) {
        callbacks.handlers[type] = handler
    }

    public var onSnapshot: ((TemplateRenderSnapshot) -> Void)? {
        get { callbacks.onSnapshot }
        set { callbacks.onSnapshot = newValue }
    }
    public var onBatch: (([RenderOperation]) throws -> Void)? {
        get { callbacks.onBatch }
        set { callbacks.onBatch = newValue }
    }
    func renderBatches(with renderer: NativeRenderer, didRender: @escaping () -> Void) {
        callbacks.onNativeBatch = { [weak renderer] operations, values in
            guard let renderer else { return }
            try renderer.apply(operations, values: values)
            didRender()
        }
    }
    public var onError: ((String) -> Void)? {
        get { callbacks.onError }
        set { callbacks.onError = newValue }
    }

    public init(debugSnapshots: Bool = false) {
        let retained = Unmanaged.passRetained(callbacks).toOpaque()
        runtime = TemplateXAppleAsyncCreateTypedWithActions(
            retained,
            txMeasureText,
            { context, snapshot, error in
                guard let context, let snapshot, let error else { return }
                Unmanaged<Callbacks>.fromOpaque(context).takeUnretainedValue()
                    .commit(String(cString: snapshot), error: String(cString: error))
            },
            { context, sequence, error in
                guard let context, let error else { return }
                Unmanaged<Callbacks>.fromOpaque(context).takeUnretainedValue().operation(
                    String(cString: error), terminal: sequence == 0)
            },
            { context in
                if let context { Unmanaged<Callbacks>.fromOpaque(context).release() }
            },
            { context, run, task in
                guard let context, let run, let task else { return }
                Unmanaged<Callbacks>.fromOpaque(context).takeUnretainedValue().scheduleFrame { run(task) }
            }, debugSnapshots,
            { context, operations, count, values, valueCount in
                guard let context else { return false }
                return Unmanaged<Callbacks>.fromOpaque(context).takeUnretainedValue().applyBatch(
                    UnsafeBufferPointer(start: operations, count: count),
                    values: UnsafeBufferPointer(start: values, count: valueCount))
            },
            { context, json in
                guard let context, let json else { return }
                Unmanaged<Callbacks>.fromOpaque(context).takeUnretainedValue().actions(String(cString: json))
            })
        callbacks.onFailure = { [weak self] in self?.close() }
        applyTheme(TemplateConfiguration.themeJSON)
        themeObserver = TemplateConfiguration.observe { [weak self] json in self?.applyTheme(json) }
    }

    private func applyTheme(_ json: String) {
        guard let runtime else { return }
        json.withCString { TemplateXAppleAsyncUpdateTheme(runtime, $0) }
    }

    public nonisolated static func compileTemplateToBinary(_ json: String, cacheDirectory: URL? = nil) throws -> Data {
        guard let compiler = TemplateXEngineCreate() else { throw NSError(domain: "TemplateX", code: 1) }
        defer { TemplateXEngineDestroy(compiler) }
        var bytes: UnsafeRawPointer?
        var size = 0
        let result = TemplateXCompileTemplateToBinaryCached(compiler, json, cacheDirectory?.path, &bytes, &size)
        guard let bytes else {
            throw NSError(
                domain: "TemplateX", code: 1,
                userInfo: [NSLocalizedDescriptionKey: result.map { String(cString: $0) } ?? "Compilation failed"])
        }
        return Data(bytes: bytes, count: size)
    }

    public func loadBinaryTemplate(_ template: Data, data: String, width: CGFloat, prefetchKey: String? = nil) {
        loadBinary(template, data: data, width: width, prefetchKey: prefetchKey, allowPrefetch: true)
    }

    func loadBinary(_ template: Data, data: String, width: CGFloat, prefetchKey: String?, allowPrefetch: Bool) {
        guard let runtime else {
            callbacks.onError?("Engine is closed or unavailable")
            return
        }
        template.withUnsafeBytes { bytes in
            TXAppleLoadBinary(runtime, prefetchKey, bytes.baseAddress, bytes.count, data, Float(width), allowPrefetch)
        }
    }

    public func load(_ json: String, width: CGFloat) {
        load(json, width: width, prefetchKey: nil, allowPrefetch: false)
    }

    func load(_ json: String, width: CGFloat, prefetchKey: String?, allowPrefetch: Bool) {
        guard let runtime else {
            callbacks.onError?("Engine is closed or unavailable")
            return
        }
        if allowPrefetch {
            TXAppleLoadPrefetched(runtime, prefetchKey, json, Float(width))
        } else {
            TemplateXAppleAsyncLoad(runtime, json, Float(width))
        }
    }
    public func registerComponent(_ manifest: String) {
        guard let runtime else {
            callbacks.onError?("Engine is closed or unavailable")
            return
        }
        manifest.withCString { TemplateXAppleAsyncRegisterComponent(runtime, $0) }
    }
    public func applyListEdit(_ edit: String) {
        guard let runtime else {
            callbacks.onError?("Engine is closed or unavailable")
            return
        }
        edit.withCString { TemplateXAppleAsyncListEdit(runtime, $0) }
    }
    public func updateData(_ patch: String) {
        guard let runtime else {
            callbacks.onError?("Engine is closed or unavailable")
            return
        }
        patch.withCString { TemplateXAppleAsyncUpdate(runtime, $0) }
    }
    public func dispatch(_ handle: String, payload: String = "{}") {
        guard let runtime else {
            callbacks.onError?("Engine is closed or unavailable")
            return
        }
        handle.withCString { event in
            payload.withCString { data in
                TemplateXAppleAsyncDispatch(runtime, event, data)
            }
        }
    }
    public func resize(_ width: CGFloat) { if let runtime { TemplateXAppleAsyncResize(runtime, Float(width)) } }
    @_spi(Testing) public var urgentWindowFlushCount: Int { callbacks.urgentFlushCount }

    func setVisibleWindowMiss(_ id: String, missing: Bool) {
        callbacks.setVisibleWindowMiss(id, missing: missing)
    }

    public func setListWindow(_ id: String, first: Int, count: Int) {
        guard let runtime, first >= 0, count >= 0 else { return }
        id.withCString { TemplateXAppleAsyncSetListWindow(runtime, $0, first, count) }
    }
    public func close() {
        guard runtime != nil else { return }
        TemplateConfiguration.removeObserver(themeObserver)
        themeObserver = nil
        callbacks.closed = true
        callbacks.onSnapshot = nil
        callbacks.onNativeBatch = nil
        callbacks.onAction = nil
        callbacks.handlers.removeAll()
        callbacks.onBatch = nil
        callbacks.onFailure = nil
        callbacks.onError = nil
        TemplateXAppleAsyncDestroy(runtime)
        runtime = nil
    }
    deinit {
        MainActor.assumeIsolated { close() }
    }
}
