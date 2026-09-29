import UIKit

@MainActor
public final class TXNativeRenderer: NSObject, UIGestureRecognizerDelegate {
    private final class Node {
        let id: String
        let type: String
        var view: UIView?
        var props: [String: TXJSONValue] = [:]
        var style: [String: TXJSONValue] = [:]
        var event = ""
        var parent: String?
        var children: [String] = []
        var frame = CGRect.zero
        init(_ id: String, _ type: String) { self.id = id; self.type = type }

        func resolved() -> TXDocumentSnapshot.Node {
            func string(_ value: TXJSONValue?) -> String? { if case let .string(text)? = value { return text }; return nil }
            func number(_ name: String, _ fallback: Double) -> CGFloat {
                if case let .number(value)? = style[name] { return CGFloat(value) }; return CGFloat(fallback)
            }
            let disabled: Bool
            if case let .boolean(value)? = props["disabled"] { disabled = value } else { disabled = false }
            return TXDocumentSnapshot.Node(id: id, type: type, text: string(props["text"]) ?? "", action: event,
                disabled: disabled, fontSize: number("fontSize", 15), fontWeight: Int(number("fontWeight", 400)),
                maxLines: Int(number("maxLines", 0)), textAlign: string(style["textAlign"]),
                lineHeight: number("lineHeight", 0), letterSpacing: number("letterSpacing", 0), padding: number("padding", 0),
                url: string(props["url"]), description: string(props["description"]), fit: string(props["fit"]),
                placeholder: string(props["placeholder"]), backgroundColor: string(style["backgroundColor"]),
                color: string(style["color"]), props: props,
                x: frame.minX, y: frame.minY, width: frame.width, height: frame.height)
        }
    }
    public struct Failure: LocalizedError {
        public let message: String
        public var errorDescription: String? { message }
    }
    private let host: UIView
    private let dispatch: (String, String, String) -> Void
    private let requiresEventHandle: Bool
    private let components: TXNativeComponentRegistry
    private let imageLoader: TXImageLoader
    private var nodes: [String: Node] = [:]
    private var root: String?
    private var closed = false
    public private(set) var size = CGSize.zero

    public init(host: UIView, engine: TXAsyncDocumentEngine, imageLoader: TXImageLoader,
                components: TXNativeComponentRegistry? = nil) {
        self.host = host; self.imageLoader = imageLoader; self.components = components ?? TXNativeComponentRegistry()
        self.requiresEventHandle = true
        self.dispatch = { _, handle, payload in engine.dispatch(handle, payload: payload) }
        super.init()
    }
    public init(host: UIView, engine: TXA2UIDocumentEngine, imageLoader: TXImageLoader,
                components: TXNativeComponentRegistry? = nil) {
        self.host = host; self.imageLoader = imageLoader; self.components = components ?? TXNativeComponentRegistry()
        self.requiresEventHandle = false
        self.dispatch = { id, _, _ in engine.dispatch(id) }
        super.init()
    }
    public func view(for id: String) -> UIView? { nodes[id]?.view }
    public func resolvedNode(_ id: String) -> TXDocumentSnapshot.Node? { nodes[id]?.resolved() }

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
            case "View", "Row", "Column", "List": view = TXView()
            case "Card": view = TXNativeCardView(frame: .zero)
            case "Text": view = TXNativeTextView()
            case "Image":
                let image = TXNativeImageView(loader: imageLoader); image.rendererOwned = true; view = image
            case "Button":
                let button = UIButton(type: .system)
                let id = node.id
                button.addAction(UIAction { [weak self, weak button] _ in
                    guard let self, !self.closed, let button, let node = self.nodes[id],
                          node.view === button, button.isEnabled,
                          !self.requiresEventHandle || !node.event.isEmpty else { return }
                    self.dispatch(id, node.event, "{}")
                }, for: .touchUpInside)
                button.backgroundColor = UIColor(red: 0x24 / 255, green: 0x5d / 255, blue: 0x4c / 255, alpha: 1)
                button.setTitleColor(.white, for: .normal); button.layer.cornerRadius = 10
                view = button
            default: throw Failure(message: "Missing native component: \(node.type)")
            }
        }
        view.accessibilityIdentifier = node.id; node.view = view
        if !(view is UIButton) {
            let tap = UITapGestureRecognizer(target: self, action: #selector(handleTap(_:)))
            tap.cancelsTouchesInView = false
            tap.delegate = self
            view.addGestureRecognizer(tap)
        }
        return view
    }

    @objc private func handleTap(_ recognizer: UITapGestureRecognizer) {
        guard !closed, let view = recognizer.view,
              let node = nodes.values.first(where: { $0.view === view }), !node.event.isEmpty else { return }
        dispatch(node.id, node.event, "{}")
    }

    public func gestureRecognizer(_ gestureRecognizer: UIGestureRecognizer, shouldReceive touch: UITouch) -> Bool {
        guard let hostView = gestureRecognizer.view,
              let owner = nodes.values.first(where: { $0.view === hostView }), !owner.event.isEmpty else { return false }
        var touched = touch.view
        while let view = touched, view !== hostView {
            if let child = nodes.values.first(where: { $0.view === view }),
               !child.event.isEmpty || (child.type == "Button" && !requiresEventHandle) { return false }
            touched = view.superview
        }
        return touched === hostView
    }

    public func apply(_ operations: [TXRenderOperation]) throws {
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
                (view as? TXNativeImageView)?.releaseImage(); view.removeFromSuperview()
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
            if !(view is UIButton) { view.gestureRecognizers?.forEach { $0.isEnabled = !node.event.isEmpty } }
            if components.supports(node.type) { components.update(view, node: value) }
            else if let text = view as? TXNativeTextView { text.configure(value) }
            else if let image = view as? TXNativeImageView {
                image.onLoad = { [weak self, weak image] url, bitmap in
                    guard let self, !self.closed, let image, let current = self.nodes[id], current.view === image,
                          case let .string(handle)? = current.props["loadAction"], !handle.isEmpty else { return }
                    let payload = try? JSONSerialization.data(withJSONObject: ["url": url,
                        "width": bitmap.cgImage?.width ?? Int(bitmap.size.width * bitmap.scale),
                        "height": bitmap.cgImage?.height ?? Int(bitmap.size.height * bitmap.scale)])
                    self.dispatch(id, handle, payload.flatMap { String(data: $0, encoding: .utf8) } ?? "{}")
                }
                image.onError = { [weak self, weak image] url in
                    guard let self, !self.closed, let image, let current = self.nodes[id], current.view === image,
                          case let .string(handle)? = current.props["errorAction"], !handle.isEmpty else { return }
                    let payload = try? JSONSerialization.data(withJSONObject: ["url": url])
                    self.dispatch(id, handle, payload.flatMap { String(data: $0, encoding: .utf8) } ?? "{}")
                }
                image.configure(value)
            }
            else if let button = view as? UIButton {
                button.isEnabled = !value.disabled && (!requiresEventHandle || !value.action.isEmpty)
                button.setTitle(value.text, for: .normal)
                button.titleLabel?.font = .systemFont(ofSize: value.fontSize, weight: .templateX(value.fontWeight))
            }
            if let hex = value.backgroundColor, let color = UIColor(templateXHex: hex) { view.backgroundColor = color }
            else if node.type == "View" || node.type == "Row" || node.type == "Column" || node.type == "Text" { view.backgroundColor = .clear }
        }
    }

    public func close() {
        guard !closed else { return }
        closed = true
        for node in nodes.values { (node.view as? TXNativeImageView)?.releaseImage(); node.view?.removeFromSuperview() }
        nodes.removeAll(); root = nil; size = .zero
    }
}
