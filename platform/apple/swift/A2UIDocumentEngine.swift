import Foundation
import UIKit

@_implementationOnly import CxxStdlib
@_implementationOnly import TemplateXCore

@MainActor
public final class TXA2UIDocumentEngine {
    public struct EngineError: LocalizedError {
        public let message: String
        public var errorDescription: String? { message }
    }

    public var onSnapshot: ((TXDocumentSnapshot) -> Void)? {
        didSet { renderer?.onSnapshot = onSnapshot }
    }
    public var onBatch: (([TXRenderOperation]) throws -> Void)? {
        didSet { renderer?.onBatch = onBatch }
    }
    public var onError: ((String) -> Void)?
    public var onAction: ((String) -> Void)?
    public var onDeleted: (() -> Void)?

    private var processor = templatex.A2UIProcessor()
    private var renderer: TXAsyncDocumentEngine?
    private let debugSnapshots: Bool
    private var closed = false

    private func renderEngine() -> TXAsyncDocumentEngine {
        if let renderer { return renderer }
        let engine = TXAsyncDocumentEngine(debugSnapshots: debugSnapshots)
        engine.onSnapshot = onSnapshot
        engine.onBatch = onBatch
        engine.onError = { [weak self, weak engine] message in
            guard let self else { return }
            let report = self.onError
            if engine?.isClosed == true { self.close() }
            report?(message)
        }
        renderer = engine
        return engine
    }
    private var lastTemplate: String?
    private var lastDataKeys: Set<String> = []
    private var width: CGFloat = 390

    public init(debugSnapshots: Bool = false) { self.debugSnapshots = debugSnapshots }

    private func requireOpen() throws {
        if closed { throw EngineError(message: "A2UI engine is closed") }
    }

    public func applyMessage(_ message: String, width: CGFloat) throws {
        try requireOpen()
        guard width.isFinite, (160...4096).contains(width) else { throw EngineError(message: "Invalid width") }
        self.width = width
        try consume(processor.applyMessage(std.string(message)))
    }

    public func action(for componentId: String) throws -> String {
        try requireOpen()
        var action = try object(processor.event(std.string(componentId)))
        action["timestamp"] = ISO8601DateFormatter().string(from: Date())
        return try encode(["version": "v0.9.1", "action": action])
    }

    public func resize(_ width: CGFloat) {
        guard !closed else {
            onError?("A2UI engine is closed")
            return
        }
        guard width.isFinite, (160...4096).contains(width) else {
            onError?("Invalid width")
            return
        }
        self.width = width
        renderer?.resize(width)
    }

    public func dispatch(_ componentId: String) {
        do {
            let event = try action(for: componentId)
            onAction?(event)
        } catch { onError?(error.localizedDescription) }
    }

    public func reset() {
        guard !closed else {
            onError?("A2UI engine is closed")
            return
        }
        guard processor.reset() else {
            onError?("Unable to reset A2UI processor")
            return
        }
        deleteSurface()
    }

    private func deleteSurface() {
        // Close first: queued engine/layout/frame callbacks must not resurrect
        // a removed Surface. A subsequent Surface gets a fresh full mount.
        renderer?.close()
        renderer = nil
        lastTemplate = nil
        lastDataKeys.removeAll()
        onDeleted?()
    }

    public func close() {
        guard !closed else { return }
        closed = true
        renderer?.close()
        renderer = nil
        processor.close()
        lastTemplate = nil
        lastDataKeys.removeAll()
        onSnapshot = nil
        onBatch = nil
        onError = nil
        onAction = nil
        onDeleted = nil
    }

    private func consume(_ response: std.string) throws {
        let output = try object(response)
        let result = output
        if result["deleted"] as? Bool == true {
            deleteSurface()
            return
        }
        guard let document = result["document"] as? [String: Any],
            let template = document["template"],
            let data = document["data"] as? [String: Any]
        else { return }
        let templateJSON = try encode(template)
        let dataJSON = try encode(data)
        let keys = Set(data.keys)
        if lastTemplate == templateJSON && lastDataKeys.isSubset(of: keys) {
            renderEngine().updateData(dataJSON)
        } else {
            renderEngine().load(try encode(document), width: width)
        }
        lastTemplate = templateJSON
        lastDataKeys = keys
    }

    private func object(_ value: std.string) throws -> [String: Any] {
        guard let data = String(value).data(using: .utf8),
            let object = try JSONSerialization.jsonObject(with: data) as? [String: Any]
        else {
            throw EngineError(message: "Invalid A2UI processor response")
        }
        if let message = object["error"] as? String { throw EngineError(message: message) }
        return object
    }

    private func encode(_ value: Any) throws -> String {
        let data = try JSONSerialization.data(withJSONObject: value, options: [.sortedKeys])
        guard let result = String(data: data, encoding: .utf8) else {
            throw EngineError(message: "Failed to encode A2UI document")
        }
        return result
    }
}
