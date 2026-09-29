import Foundation
import UIKit

@MainActor
public final class TXNativeComponentRegistry {
    public struct Factory {
        public let create: (TXDocumentSnapshot.Node) -> UIView
        public let update: (UIView, TXDocumentSnapshot.Node) -> Void

        public init(create: @escaping (TXDocumentSnapshot.Node) -> UIView,
                    update: @escaping (UIView, TXDocumentSnapshot.Node) -> Void) {
            self.create = create
            self.update = update
        }
    }

    private var factories: [String: Factory] = [:]

    public init() {}

    public func register(_ manifest: String, with engine: TXAsyncDocumentEngine, factory: Factory) throws {
        let object = try JSONSerialization.jsonObject(with: Data(manifest.utf8)) as? [String: Any]
        guard let name = object?["name"] as? String, !name.isEmpty, factories[name] == nil else {
            throw NSError(domain: "TemplateX", code: 1, userInfo: [NSLocalizedDescriptionKey: "Invalid or duplicate custom component name"])
        }
        factories[name] = factory
        engine.registerComponent(manifest)
    }

    public func create(_ node: TXDocumentSnapshot.Node) -> UIView? { factories[node.type]?.create(node) }
    public func update(_ view: UIView, node: TXDocumentSnapshot.Node) { factories[node.type]?.update(view, node) }
    public func supports(_ type: String) -> Bool { factories[type] != nil }
}
