import UIKit

@MainActor
final class TXNodeInteraction: NSObject, UIGestureRecognizerDelegate {
    private let lookup: (String) -> TXRenderNode?
    private let viewForNode: (String) -> UIView?
    private let dispatch: (String, String) -> Void
    private let active: () -> Bool
    private let requiresEventHandle: Bool
    private var owners: [ObjectIdentifier: String] = [:]
    private var taps: [ObjectIdentifier: UITapGestureRecognizer] = [:]

    init(
        requiresEventHandle: Bool, lookup: @escaping (String) -> TXRenderNode?,
        viewForNode: @escaping (String) -> UIView?,
        active: @escaping () -> Bool, dispatch: @escaping (String, String) -> Void
    ) {
        self.requiresEventHandle = requiresEventHandle
        self.lookup = lookup
        self.viewForNode = viewForNode
        self.active = active
        self.dispatch = dispatch
    }

    func attach(_ view: UIView, to node: TXRenderNode) {
        owners[ObjectIdentifier(view)] = node.id
        if node.type == "CheckBox" { return }
        if let button = view as? UIButton {
            let id = node.id
            button.addAction(
                UIAction { [weak self, weak button] _ in
                    guard let self, let button, self.active(), let current = self.lookup(id),
                        self.viewForNode(id) === button, button.isEnabled,
                        !self.requiresEventHandle || !current.event.isEmpty
                    else { return }
                    self.dispatch(id, current.event)
                }, for: .touchUpInside)
        }
    }

    func update(_ view: UIView, node: TXRenderNode) {
        let key = ObjectIdentifier(view)
        if let tap = taps[key] {
            tap.isEnabled = !node.event.isEmpty
        } else if !node.event.isEmpty, node.type != "CheckBox", !(view is UIButton) {
            let tap = UITapGestureRecognizer(target: self, action: #selector(handleTap(_:)))
            tap.cancelsTouchesInView = false
            tap.delegate = self
            view.addGestureRecognizer(tap)
            taps[key] = tap
        }
    }

    func detach(_ view: UIView) {
        let key = ObjectIdentifier(view)
        owners.removeValue(forKey: key)
        if let tap = taps.removeValue(forKey: key) { view.removeGestureRecognizer(tap) }
    }
    func clear() {
        owners.removeAll()
        taps.removeAll()
    }

    @objc private func handleTap(_ recognizer: UITapGestureRecognizer) {
        guard active(), let view = recognizer.view,
            let id = owners[ObjectIdentifier(view)], let node = lookup(id), !node.event.isEmpty
        else { return }
        dispatch(id, node.event)
    }

    func gestureRecognizer(_ gestureRecognizer: UIGestureRecognizer, shouldReceive touch: UITouch) -> Bool {
        guard let hostView = gestureRecognizer.view,
            let id = owners[ObjectIdentifier(hostView)], let owner = lookup(id), !owner.event.isEmpty
        else { return false }
        var touched = touch.view
        while let view = touched, view !== hostView {
            if let childID = owners[ObjectIdentifier(view)], let child = lookup(childID),
                !child.event.isEmpty || child.type == "CheckBox" || (child.type == "Button" && !requiresEventHandle)
            {
                return false
            }
            touched = view.superview
        }
        return touched === hostView
    }
}
