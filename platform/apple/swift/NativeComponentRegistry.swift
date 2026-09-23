import Foundation
import UIKit

@MainActor
public final class NativeComponentRegistry {
    public struct Factory {
        public let create: (DocumentSnapshot.Node) -> UIView
        public let update: (UIView, DocumentSnapshot.Node) -> Void

        public init(create: @escaping (DocumentSnapshot.Node) -> UIView,
                    update: @escaping (UIView, DocumentSnapshot.Node) -> Void) {
            self.create = create
            self.update = update
        }
    }

    private var factories: [String: Factory] = [:]

    public init() {}

    public func register(_ manifest: String, with engine: AsyncDocumentEngine, factory: Factory) throws {
        let object = try JSONSerialization.jsonObject(with: Data(manifest.utf8)) as? [String: Any]
        guard let name = object?["name"] as? String, !name.isEmpty, factories[name] == nil else {
            throw NSError(domain: "TemplateX", code: 1, userInfo: [NSLocalizedDescriptionKey: "Invalid or duplicate custom component name"])
        }
        factories[name] = factory
        engine.registerComponent(manifest)
    }

    public func create(_ node: DocumentSnapshot.Node) -> UIView? { factories[node.type]?.create(node) }
    public func update(_ view: UIView, node: DocumentSnapshot.Node) { factories[node.type]?.update(view, node) }
    public func supports(_ type: String) -> Bool { factories[type] != nil }
}
