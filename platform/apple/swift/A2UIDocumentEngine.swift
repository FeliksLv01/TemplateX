import CxxStdlib
import Foundation
import TemplateXCore
import UIKit

@MainActor
public final class A2UIDocumentEngine {
    public struct EngineError: LocalizedError {
        public let message: String
        public var errorDescription: String? { message }
    }

    public var onSnapshot: ((DocumentSnapshot) -> Void)? {
        didSet { renderer.onSnapshot = onSnapshot }
    }
    public var onError: ((String) -> Void)? {
        didSet { renderer.onError = onError }
    }
    public var onDeleted: (() -> Void)?

    private var processor = templatex.A2UIProcessor()
    private lazy var renderer: AsyncDocumentEngine = {
        let engine = AsyncDocumentEngine(snapshotCompatibility: true)
        engine.onSnapshot = onSnapshot
        engine.onError = onError
        return engine
    }()
    private var lastTemplate: String?
    private var lastDataKeys: Set<String> = []
    private var width: CGFloat = 390

    public init() {}

    public func applyMessage(_ message: String, width: CGFloat) throws {
        self.width = width
        try consume(processor.applyMessage(std.string(message)))
    }

    public func action(for componentId: String) throws -> String {
        var action = try object(processor.event(std.string(componentId)))
        action["timestamp"] = ISO8601DateFormatter().string(from: Date())
        return try encode(["version": "v0.9.1", "action": action])
    }

    public func resize(_ width: CGFloat) {
        self.width = width
        renderer.resize(width)
    }

    public func reset() {
        processor.reset()
        lastTemplate = nil
        lastDataKeys.removeAll()
        onDeleted?()
    }

    public func close() { renderer.close() }

    private func consume(_ response: std.string) throws {
        let output = try object(response)
        let result = output
        if result["deleted"] as? Bool == true {
            lastTemplate = nil
            lastDataKeys.removeAll()
            onDeleted?()
            return
        }
        guard let document = result["document"] as? [String: Any],
              let template = document["template"],
              let data = document["data"] as? [String: Any] else { return }
        let templateJSON = try encode(template)
        let dataJSON = try encode(data)
        let keys = Set(data.keys)
        if lastTemplate == templateJSON && lastDataKeys.isSubset(of: keys) {
            renderer.updateData(dataJSON)
        } else {
            renderer.load(try encode(document), width: width)
        }
        lastTemplate = templateJSON
        lastDataKeys = keys
    }

    private func object(_ value: std.string) throws -> [String: Any] {
        guard let data = String(value).data(using: .utf8),
              let object = try JSONSerialization.jsonObject(with: data) as? [String: Any] else {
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
