import UIKit

@MainActor
public final class NativeRenderer {
    private final class Node {
        let id: String
        let type: String
        var view: UIView?
        var props: [String: JSONValue] = [:]
        var style: [String: JSONValue] = [:]
        var event = ""
        var parent: String?
        var children: [String] = []
        var frame = CGRect.zero
        init(_ id: String, _ type: String) { self.id = id; self.type = type }

        func resolved() -> DocumentSnapshot.Node {
            func string(_ value: JSONValue?) -> String? { if case let .string(text)? = value { return text }; return nil }
            func number(_ name: String, _ fallback: Double) -> CGFloat {
                if case let .number(value)? = style[name] { return CGFloat(value) }; return CGFloat(fallback)
            }
            let disabled: Bool
            if case let .boolean(value)? = props["disabled"] { disabled = value } else { disabled = false }
            return DocumentSnapshot.Node(id: id, type: type, text: string(props["text"]) ?? "", action: event,
                disabled: disabled, fontSize: number("fontSize", 15), fontWeight: Int(number("fontWeight", 400)),
                maxLines: Int(number("maxLines", 0)), padding: number("padding", 0),
                url: string(props["url"]), description: string(props["description"]), fit: string(props["fit"]), props: props,
                x: frame.minX, y: frame.minY, width: frame.width, height: frame.height)
        }
    }
    public struct Failure: LocalizedError {
        public let message: String
        public var errorDescription: String? { message }
    }
    private let host: UIView
    private let dispatch: (String, String) -> Void
    private let requiresEventHandle: Bool
    private let components: NativeComponentRegistry
    private let imageLoader: ImageLoader
    private var nodes: [String: Node] = [:]
    private var root: String?
    private var closed = false
    public private(set) var size = CGSize.zero

    public init(host: UIView, engine: AsyncDocumentEngine, imageLoader: ImageLoader,
                components: NativeComponentRegistry? = nil) {
        self.host = host; self.imageLoader = imageLoader; self.components = components ?? NativeComponentRegistry()
        self.requiresEventHandle = true
        self.dispatch = { _, handle in engine.dispatch(handle) }
    }
    public init(host: UIView, engine: A2UIDocumentEngine, imageLoader: ImageLoader,
                components: NativeComponentRegistry? = nil) {
        self.host = host; self.imageLoader = imageLoader; self.components = components ?? NativeComponentRegistry()
        self.requiresEventHandle = false
        self.dispatch = { id, _ in engine.dispatch(id) }
    }
    public func view(for id: String) -> UIView? { nodes[id]?.view }
    public func resolvedNode(_ id: String) -> DocumentSnapshot.Node? { nodes[id]?.resolved() }

    private func node(_ id: String) throws -> Node {
        guard let node = nodes[id] else { throw Failure(message: "Missing node: \(id)") }
        return node
    }
    private func materialize(_ node: Node) throws -> UIView {
        if let view = node.view { return view }
        let view: UIView
        if components.supports(node.type), let custom = components.create(node.resolved()) { view = custom }
        else {
            switch node.type {
            case "View", "Row", "Column", "List": view = UIView()
            case "Card": view = NativeCardView(frame: .zero)
            case "Text": view = NativeTextView()
            case "Image":
                let image = NativeImageView(loader: imageLoader); image.rendererOwned = true; view = image
            case "Button":
                let button = UIButton(type: .system)
                let id = node.id
                button.addAction(UIAction { [weak self, weak button] _ in
                    guard let self, !self.closed, let button, let node = self.nodes[id],
                          node.view === button, button.isEnabled,
                          !self.requiresEventHandle || !node.event.isEmpty else { return }
                    self.dispatch(id, node.event)
                }, for: .touchUpInside)
                button.backgroundColor = UIColor(red: 0x24 / 255, green: 0x5d / 255, blue: 0x4c / 255, alpha: 1)
                button.setTitleColor(.white, for: .normal); button.layer.cornerRadius = 10
                view = button
            default: throw Failure(message: "Missing native component: \(node.type)")
            }
        }
        view.accessibilityIdentifier = node.id; node.view = view
        return view
    }

    public func apply(_ operations: [RenderOperation]) throws {
        guard !closed else { throw Failure(message: "Renderer is closed") }
        var changed = Set<String>()
        for operation in operations {
            switch operation {
            case let .create(id, type):
                guard nodes[id] == nil else { throw Failure(message: "Duplicate node: \(id)") }
                nodes[id] = Node(id, type); changed.insert(id)
            case let .property(id, domain, name, value):
                let node = try node(id)
                if domain == .props { node.props[name] = value } else { node.style[name] = value }
                changed.insert(id)
            case let .event(id, handle): try node(id).event = handle; changed.insert(id)
            case let .insert(parentID, childID, index):
                let parent = try node(parentID), child = try node(childID)
                guard child.parent == nil, index >= 0, index <= parent.children.count else { throw Failure(message: "Invalid insert") }
                let parentView = try materialize(parent), childView = try materialize(child)
                parent.children.insert(childID, at: index); child.parent = parentID
                parentView.insertSubview(childView, at: index)
            case let .remove(parentID, childID):
                let parent = try node(parentID), child = try node(childID)
                guard child.parent == parentID, let index = parent.children.firstIndex(of: childID) else { throw Failure(message: "Invalid remove") }
                parent.children.remove(at: index); child.parent = nil; child.view?.removeFromSuperview()
            case let .delete(id):
                let node = try node(id)
                guard node.parent == nil, node.children.isEmpty else { throw Failure(message: "Delete requires detached leaf") }
                let view = try materialize(node)
                (view as? NativeImageView)?.releaseImage(); view.removeFromSuperview()
                nodes.removeValue(forKey: id); changed.remove(id)
                if root == id { root = nil }
            case let .root(id):
                if let root { nodes[root]?.view?.removeFromSuperview() }
                root = id.isEmpty ? nil : id
                if let root {
                    let node = try node(root)
                    guard node.parent == nil else { throw Failure(message: "Root has a parent") }
                    host.addSubview(try materialize(node))
                }
            case let .layout(id, frame):
                let node = try node(id)
                let oldSize = node.frame.size; node.frame = frame
                try materialize(node).frame = frame
                if oldSize != frame.size || components.supports(node.type) { changed.insert(id) }
            case let .size(size): self.size = size
            }
        }
        for id in changed {
            guard let node = nodes[id] else { continue }
            let view = try materialize(node), value = node.resolved()
            if components.supports(node.type) { components.update(view, node: value) }
            else if let text = view as? NativeTextView { text.configure(value) }
            else if let image = view as? NativeImageView { image.configure(value) }
            else if let button = view as? UIButton {
                button.isEnabled = !value.disabled && (!requiresEventHandle || !value.action.isEmpty)
                button.setTitle(value.text, for: .normal)
                button.titleLabel?.font = .systemFont(ofSize: value.fontSize, weight: value.fontWeight == 700 ? .bold : .regular)
            }
        }
    }

    public func close() {
        guard !closed else { return }
        closed = true
        for node in nodes.values { (node.view as? NativeImageView)?.releaseImage(); node.view?.removeFromSuperview() }
        nodes.removeAll(); root = nil; size = .zero
    }
}
