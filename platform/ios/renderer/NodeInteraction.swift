import UIKit

@MainActor
final class NodeInteraction: NSObject, UIGestureRecognizerDelegate {
    private let lookup: (String) -> RenderNode?
    private let viewForNode: (String) -> UIView?
    private let dispatch: (String, String) -> Void
    private let active: () -> Bool
    private let requiresEventHandle: Bool
    private var owners: [ObjectIdentifier: String] = [:]
    private var holds: [ObjectIdentifier: UILongPressGestureRecognizer] = [:]
    private var taps: [ObjectIdentifier: UITapGestureRecognizer] = [:]

    init(
        requiresEventHandle: Bool, lookup: @escaping (String) -> RenderNode?,
        viewForNode: @escaping (String) -> UIView?,
        active: @escaping () -> Bool, dispatch: @escaping (String, String) -> Void
    ) {
        self.requiresEventHandle = requiresEventHandle
        self.lookup = lookup
        self.viewForNode = viewForNode
        self.active = active
        self.dispatch = dispatch
    }

    func attach(_ view: UIView, to node: RenderNode) {
        owners[ObjectIdentifier(view)] = node.id
        if node.componentType == .checkBox { return }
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

    func update(_ view: UIView, node: RenderNode) {
        let key = ObjectIdentifier(view)
        if node.longPressEvent.isEmpty {
            if let hold = holds.removeValue(forKey: key) { view.removeGestureRecognizer(hold) }
        } else if holds[key] == nil {
            let hold = UILongPressGestureRecognizer(target: self, action: #selector(handleLongPress(_:)))
            hold.delegate = self
            view.addGestureRecognizer(hold)
            holds[key] = hold
            taps[key]?.require(toFail: hold)
        }
        if let tap = taps[key] {
            tap.isEnabled = !node.event.isEmpty
        } else if !node.event.isEmpty, node.componentType != .checkBox, !(view is UIButton) {
            let tap = UITapGestureRecognizer(target: self, action: #selector(handleTap(_:)))
            tap.cancelsTouchesInView = false
            tap.delegate = self
            view.addGestureRecognizer(tap)
            if let hold = holds[key] { tap.require(toFail: hold) }
            taps[key] = tap
        }
    }

    func detach(_ view: UIView) {
        let key = ObjectIdentifier(view)
        if let hold = holds.removeValue(forKey: key) { view.removeGestureRecognizer(hold) }
        owners.removeValue(forKey: key)
        if let tap = taps.removeValue(forKey: key) { view.removeGestureRecognizer(tap) }
    }
    func clear() {
        owners.removeAll()
        taps.removeAll()
        holds.removeAll()
    }

    @objc private func handleLongPress(_ recognizer: UILongPressGestureRecognizer) {
        guard recognizer.state == .began, active(), let view = recognizer.view,
            let id = owners[ObjectIdentifier(view)], let node = lookup(id), !node.longPressEvent.isEmpty
        else { return }
        dispatch(id, node.longPressEvent)
    }

    @objc private func handleTap(_ recognizer: UITapGestureRecognizer) {
        guard active(), let view = recognizer.view,
            let id = owners[ObjectIdentifier(view)], let node = lookup(id), !node.event.isEmpty
        else { return }
        dispatch(id, node.event)
    }

    func gestureRecognizer(_ gestureRecognizer: UIGestureRecognizer, shouldReceive touch: UITouch) -> Bool {
        let hold = gestureRecognizer is UILongPressGestureRecognizer
        guard let hostView = gestureRecognizer.view,
            let id = owners[ObjectIdentifier(hostView)], let owner = lookup(id),
            hold ? !owner.longPressEvent.isEmpty : !owner.event.isEmpty
        else { return false }
        var touched = touch.view
        while let view = touched, view !== hostView {
            if let childID = owners[ObjectIdentifier(view)], let child = lookup(childID),
                hold
                    ? !child.longPressEvent.isEmpty
                    : (!child.event.isEmpty || [.checkBox, .switch, .slider].contains(child.componentType)
                        || (child.componentType == .button && !requiresEventHandle))
            {
                return false
            }
            touched = view.superview
        }
        return touched === hostView
    }
}
