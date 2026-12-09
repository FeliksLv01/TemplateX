import Foundation
import UIKit

public struct TemplateComponentInput {
    public let id: String
    public let type: String
    public let props: [String: TemplateJSONValue]
    public let changedProps: Set<String>
    public let style: [String: TemplateJSONValue]
    public let frame: CGRect
    public let event: String
    public let catalogProps: CatalogProps?
    public let emitEvent: @MainActor (String, [String: Any]) -> Void

    public init(
        id: String,
        type: String,
        props: [String: TemplateJSONValue],
        changedProps: Set<String> = [],
        style: [String: TemplateJSONValue],
        frame: CGRect,
        event: String,
        catalogProps: CatalogProps? = nil,
        emitEvent: @escaping @MainActor (String, [String: Any]) -> Void = { _, _ in }
    ) {
        self.id = id
        self.type = type
        self.props = props
        self.changedProps = changedProps
        self.style = style
        self.frame = frame
        self.event = event
        self.catalogProps = catalogProps
        self.emitEvent = emitEvent
    }
}

@MainActor
public final class TemplateComponentRegistry {
    public struct Factory {
        public let create: (TemplateComponentInput) -> UIView
        public let update: (UIView, TemplateComponentInput) -> Void
        public let destroy: ((UIView) -> Void)?
        public let childContainer: ((UIView) -> UIView)?

        public init(
            create: @escaping (TemplateComponentInput) -> UIView,
            update: @escaping (UIView, TemplateComponentInput) -> Void,
            destroy: ((UIView) -> Void)? = nil,
            childContainer: ((UIView) -> UIView)? = nil
        ) {
            self.create = create
            self.update = update
            self.destroy = destroy
            self.childContainer = childContainer
        }
    }

    private var factories: [String: Factory] = [:]
    private var manifests: [String: String] = [:]

    public init() {}

    public func register(_ manifest: String, factory: Factory) throws {
        let name = try parseComponentName(from: manifest)
        factories[name] = factory
        manifests[name] = manifest
    }

    public func register(_ manifest: String, with engine: TemplateEngine, factory: Factory) throws {
        try register(manifest, factory: factory)
        engine.registerComponent(manifest)
    }

    public func registerCatalog(_ name: String, factory: Factory) throws {
        let manifest = try catalogManifest(for: name)
        try register(manifest, factory: factory)
    }

    public func registerCatalog(_ name: String, with engine: TemplateEngine, factory: Factory) throws {
        let manifest = try catalogManifest(for: name)
        try register(manifest, with: engine, factory: factory)
    }

    func install(into engine: TemplateEngine, inheriting defaults: TemplateComponentRegistry?) {
        if let defaults {
            for (name, manifest) in defaults.manifests where factories[name] == nil {
                factories[name] = defaults.factories[name]
                manifests[name] = manifest
            }
        }
        for manifest in manifests.values {
            engine.registerComponent(manifest)
        }
    }

    public func create(_ node: TemplateComponentInput) -> UIView? {
        factories[node.type]?.create(node)
    }

    public func update(_ view: UIView, node: TemplateComponentInput) {
        factories[node.type]?.update(view, node)
    }

    public func destroy(_ view: UIView, type: String) {
        factories[type]?.destroy?(view)
    }

    public func childContainer(for type: String, view: UIView) -> UIView? {
        factories[type]?.childContainer?(view)
    }

    public func supports(_ type: String) -> Bool {
        factories[type] != nil
    }

    private func parseComponentName(from manifest: String) throws -> String {
        let object = try JSONSerialization.jsonObject(with: Data(manifest.utf8)) as? [String: Any]
        guard let name = object?["name"] as? String, !name.isEmpty, factories[name] == nil else {
            throw NSError(
                domain: "TemplateX", code: 1,
                userInfo: [NSLocalizedDescriptionKey: "Invalid or duplicate custom component name"])
        }
        return name
    }

    private func catalogManifest(for name: String) throws -> String {
        guard let manifest = GeneratedCatalogManifest.value(for: name) else {
            throw NSError(
                domain: "TemplateX", code: 1,
                userInfo: [NSLocalizedDescriptionKey: "Unknown catalog platform component: \(name)"])
        }
        return manifest
    }
}
