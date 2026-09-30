import Foundation
import UIKit

public struct TXComponentInput {
    public let id: String
    public let type: String
    public let props: [String: TXJSONValue]
    public let style: [String: TXJSONValue]
    public let frame: CGRect
    public let event: String
    public let catalogProps: TXCatalogProps?
}

@MainActor
public final class TXNativeComponentRegistry {
    public struct Factory {
        public let create: (TXComponentInput) -> UIView
        public let update: (UIView, TXComponentInput) -> Void

        public init(
            create: @escaping (TXComponentInput) -> UIView,
            update: @escaping (UIView, TXComponentInput) -> Void
        ) {
            self.create = create
            self.update = update
        }
    }

    private var factories: [String: Factory] = [:]

    public init() {}

    public func register(_ manifest: String, with engine: TXAsyncDocumentEngine, factory: Factory) throws {
        let object = try JSONSerialization.jsonObject(with: Data(manifest.utf8)) as? [String: Any]
        guard let name = object?["name"] as? String, !name.isEmpty, factories[name] == nil else {
            throw NSError(
                domain: "TemplateX", code: 1,
                userInfo: [NSLocalizedDescriptionKey: "Invalid or duplicate custom component name"])
        }
        factories[name] = factory
        engine.registerComponent(manifest)
    }

    public func registerCatalog(_ name: String, with engine: TXAsyncDocumentEngine, factory: Factory) throws {
        guard let manifest = TXGeneratedCatalogManifest.value(for: name) else {
            throw NSError(
                domain: "TemplateX", code: 1,
                userInfo: [NSLocalizedDescriptionKey: "Unknown catalog platform component: \(name)"])
        }
        try register(manifest, with: engine, factory: factory)
    }

    public func create(_ node: TXComponentInput) -> UIView? { factories[node.type]?.create(node) }
    public func update(_ view: UIView, node: TXComponentInput) { factories[node.type]?.update(view, node) }
    public func supports(_ type: String) -> Bool { factories[type] != nil }
}
