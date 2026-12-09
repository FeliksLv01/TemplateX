import Foundation
import UIKit

public struct TemplateComponentInput {
    public let id: String
    public let type: String
    public let props: [String: TemplateJSONValue]
    public let style: [String: TemplateJSONValue]
    public let frame: CGRect
    public let event: String
    public let catalogProps: CatalogProps?
}

@MainActor
public final class TemplateComponentRegistry {
    public struct Factory {
        public let create: (TemplateComponentInput) -> UIView
        public let update: (UIView, TemplateComponentInput) -> Void

        public init(
            create: @escaping (TemplateComponentInput) -> UIView,
            update: @escaping (UIView, TemplateComponentInput) -> Void
        ) {
            self.create = create
            self.update = update
        }
    }

    private var factories: [String: Factory] = [:]

    public init() {}

    public func register(_ manifest: String, with engine: TemplateEngine, factory: Factory) throws {
        let object = try JSONSerialization.jsonObject(with: Data(manifest.utf8)) as? [String: Any]
        guard let name = object?["name"] as? String, !name.isEmpty, factories[name] == nil else {
            throw NSError(
                domain: "TemplateX", code: 1,
                userInfo: [NSLocalizedDescriptionKey: "Invalid or duplicate custom component name"])
        }
        factories[name] = factory
        engine.registerComponent(manifest)
    }

    public func registerCatalog(_ name: String, with engine: TemplateEngine, factory: Factory) throws {
        guard let manifest = GeneratedCatalogManifest.value(for: name) else {
            throw NSError(
                domain: "TemplateX", code: 1,
                userInfo: [NSLocalizedDescriptionKey: "Unknown catalog platform component: \(name)"])
        }
        try register(manifest, with: engine, factory: factory)
    }

    public func create(_ node: TemplateComponentInput) -> UIView? { factories[node.type]?.create(node) }
    public func update(_ view: UIView, node: TemplateComponentInput) { factories[node.type]?.update(view, node) }
    public func supports(_ type: String) -> Bool { factories[type] != nil }
}
