import Foundation
import UIKit

@_implementationOnly import CxxStdlib
@_implementationOnly import TemplateXCore

private final class Callbacks: NSObject {
    var onSnapshot: ((TXDocumentSnapshot) -> Void)?
    var onBatch: (([TXRenderOperation]) throws -> Void)?
    var onFailure: (() -> Void)?
    var onError: ((String) -> Void)?
    var closed = false
    private var frameTasks: [() -> Void] = []
    private var displayLink: CADisplayLink?

    func scheduleFrame(_ task: @escaping () -> Void) {
        precondition(Thread.isMainThread)
        frameTasks.append(task)
        if displayLink == nil {
            let link = CADisplayLink(target: self, selector: #selector(frame))
            link.add(to: .main, forMode: .common)
            displayLink = link
        }
    }

    @objc private func frame() {
        displayLink?.invalidate()
        displayLink = nil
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
            let value = try? JSONDecoder().decode(TXDocumentSnapshot.self, from: data)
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

    func applyBatch(_ payload: String) -> Bool {
        precondition(Thread.isMainThread)
        guard !closed else { return false }
        do {
            let batch = try JSONDecoder().decode([TXRenderOperation].self, from: Data(payload.utf8))
            try onBatch?(batch)
            return !closed
        } catch {
            let report = onError
            onFailure?()
            report?(error.localizedDescription)
            return false
        }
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
public final class TXAsyncDocumentEngine {
    private let callbacks = Callbacks()
    private var runtime: UnsafeMutableRawPointer?
    private var themeObserver: UUID?
    public var isClosed: Bool { runtime == nil }

    public var onSnapshot: ((TXDocumentSnapshot) -> Void)? {
        get { callbacks.onSnapshot }
        set { callbacks.onSnapshot = newValue }
    }
    public var onBatch: (([TXRenderOperation]) throws -> Void)? {
        get { callbacks.onBatch }
        set { callbacks.onBatch = newValue }
    }
    public var onError: ((String) -> Void)? {
        get { callbacks.onError }
        set { callbacks.onError = newValue }
    }

    public init(debugSnapshots: Bool = false) {
        let retained = Unmanaged.passRetained(callbacks).toOpaque()
        runtime = TemplateXAppleAsyncCreate(
            retained,
            { _, json, width, mode, _, _, outWidth, outHeight in
                guard let json, let outWidth, let outHeight,
                    let spec = try? JSONDecoder().decode(TextSpec.self, from: Data(String(cString: json).utf8))
                else { return }
                let layout = NativeTextLayout(spec: spec, width: mode == 0 ? 1_000_000 : CGFloat(width))
                outWidth.pointee = Float(layout.size.width)
                outHeight.pointee = Float(layout.size.height)
            },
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
            { context, payload in
                guard let context, let payload else { return false }
                return Unmanaged<Callbacks>.fromOpaque(context).takeUnretainedValue().applyBatch(
                    String(cString: payload))
            })
        callbacks.onFailure = { [weak self] in self?.close() }
        applyTheme(TXConfiguration.themeJSON)
        themeObserver = TXConfiguration.observe { [weak self] json in self?.applyTheme(json) }
    }

    private func applyTheme(_ json: String) {
        guard let runtime else { return }
        json.withCString { TemplateXAppleAsyncUpdateTheme(runtime, $0) }
    }

    public func load(_ json: String, width: CGFloat) {
        guard let runtime else {
            callbacks.onError?("Engine is closed or unavailable")
            return
        }
        json.withCString { TemplateXAppleAsyncLoad(runtime, $0, Float(width)) }
    }
    public func registerComponent(_ manifest: String) {
        guard let runtime else {
            callbacks.onError?("Engine is closed or unavailable")
            return
        }
        manifest.withCString { TemplateXAppleAsyncRegisterComponent(runtime, $0) }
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
    public func setListWindow(_ id: String, first: Int, count: Int) {
        guard let runtime, first >= 0, count >= 0 else { return }
        id.withCString { TemplateXAppleAsyncSetListWindow(runtime, $0, first, count) }
    }
    public func close() {
        guard runtime != nil else { return }
        TXConfiguration.removeObserver(themeObserver)
        themeObserver = nil
        callbacks.closed = true
        callbacks.onSnapshot = nil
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
