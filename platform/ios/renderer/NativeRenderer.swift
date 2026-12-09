import UIKit

@_implementationOnly import TemplateXCore

struct DirtyMask: OptionSet {
    let rawValue: UInt8
    static let full = Self(rawValue: 1)
    static let content = Self(rawValue: 2)
    static let appearance = Self(rawValue: 4)
    static let event = Self(rawValue: 8)
}

@MainActor
public final class NativeRenderer: NSObject {
    public struct Failure: LocalizedError {
        public let message: String
        public var errorDescription: String? { message }
    }
    private let host: UIView
    private let dispatch: (String, String, String) -> Void
    private let setListWindow: (String, Int, Int) -> Void
    private let visibleWindowMiss: (String, Bool) -> Void
    private let requiresEventHandle: Bool
    private let components: TemplateComponentRegistry
    private let imageLoader: TemplateImageLoader
    private var uis: [String: Component] = [:]
    private var dirtyUIs: [Component] = []
    private var applying = false
    private var root: String?
    private var closed = false
    private let pool = ViewReusePool()
    private let styler = ViewStyler()
    private lazy var interaction = NodeInteraction(
        requiresEventHandle: requiresEventHandle,
        lookup: { [weak self] id in self?.uis[id]?.node }, viewForNode: { [weak self] id in self?.uis[id]?.view },
        active: { [weak self] in self?.closed == false },
        dispatch: { [weak self] id, handle in self?.dispatch(id, handle, "{}") })
    public private(set) var size = CGSize.zero

    public init(
        host: UIView, engine: TemplateEngine, imageLoader: TemplateImageLoader,
        components: TemplateComponentRegistry? = nil
    ) {
        self.host = host
        self.imageLoader = imageLoader
        self.components = components ?? TemplateComponentRegistry()
        self.visibleWindowMiss = { engine.setVisibleWindowMiss($0, missing: $1) }
        self.requiresEventHandle = true
        self.dispatch = { _, handle, payload in engine.dispatch(handle, payload: payload) }
        self.setListWindow = { id, first, count in engine.setListWindow(id, first: first, count: count) }
        super.init()
    }
    public init(
        host: UIView, engine: TemplateA2UIEngine, imageLoader: TemplateImageLoader,
        components: TemplateComponentRegistry? = nil
    ) {
        self.host = host
        self.imageLoader = imageLoader
        self.components = components ?? TemplateComponentRegistry()
        self.visibleWindowMiss = { _, _ in }
        self.requiresEventHandle = false
        self.dispatch = { id, _, _ in engine.dispatch(id) }
        self.setListWindow = { _, _, _ in }
        super.init()
    }
    public func view(for id: String) -> UIView? { uis[id]?.view }
    public func resolvedNode(_ id: String) -> TemplateRenderSnapshot.Node? { uis[id]?.node.debugSnapshot() }

    private func ui(_ id: String) throws -> Component {
        guard let ui = uis[id] else { throw Failure(message: "Missing node: \(id)") }
        return ui
    }
    private func materialize(_ ui: Component) throws -> UIView {
        if let view = ui.view { return view }
        let view = try pool.take(for: ui.node) ?? ui.makeView(imageLoader: imageLoader, components: components)
        view.accessibilityIdentifier = ui.node.id
        ui.view = view
        ui.childFrames = { [weak self, weak ui] in
            guard let self, let ui else { return [] }
            return ui.node.children.compactMap { self.uis[$0]?.node.frame }
        }
        if let list = ui as? ListComponent {
            list.cellView = { [weak self] id in
                guard let self else { throw Failure(message: "Renderer is closed") }
                return try self.materializeSubtree(id)
            }
            let id = ui.node.id
            list.visibleWindowMiss = { [weak self] in self?.visibleWindowMiss(id, $0) }
            list.cellSize = { [weak self] id in self?.uis[id]?.node.frame.size ?? .zero }
            list.requestWindow = { [weak self] id, first, count in self?.setListWindow(id, first, count) }
            list.onNestedScroll = { [weak self, weak list] sv in
                guard let self, let list else { return }
                self.findAncestorScroll(of: list.node)?.handleInnerDidScroll(sv)
            }
        }
        if let tabs = ui as? TabsComponent {
            let id = ui.node.id
            tabs.setPageWindowActive = { [weak self] id, active in self?.setWindowActive(id, active) }
            tabs.onChange = { [weak self, weak tabs] index in
                guard let self, !self.closed, let tabs, self.uis[id] === tabs,
                    !tabs.node.typed.tabsProperties.changeAction.isEmpty,
                    let data = try? JSONSerialization.data(withJSONObject: ["index": index]),
                    let payload = String(data: data, encoding: .utf8)
                else { return }
                self.dispatch(id, tabs.node.typed.tabsProperties.changeAction, payload)
            }
            findAncestorScroll(of: tabs.node)?.attachNestedTabs(tabs)
        }
        if let rich = view as? NativeRichTextView {
            let id = ui.node.id
            rich.onSpan = { [weak self, weak ui] action in
                guard let self, let ui, self.uis[id] === ui, !self.closed,
                    let data = try? JSONSerialization.data(withJSONObject: ["action": action]),
                    let payload = String(data: data, encoding: .utf8)
                else { return }
                self.dispatch(id, "span:" + id, payload)
            }
        }
        if let custom = ui as? CustomComponent {
            let id = ui.node.id
            custom.onCustomEvent = { [weak self, weak custom] eventName, payload in
                guard let self, !self.closed, let custom, self.uis[id] === custom, !eventName.isEmpty else { return }
                let jsonPayload: String
                if JSONSerialization.isValidJSONObject(payload),
                    let data = try? JSONSerialization.data(withJSONObject: payload),
                    let encoded = String(data: data, encoding: .utf8)
                {
                    jsonPayload = encoded
                } else {
                    jsonPayload = "{}"
                }
                self.dispatch(id, "custom:\(id):\(eventName)", jsonPayload)
            }
        }
        interaction.attach(view, to: ui.node)
        if let control = ui as? ControlComponent {
            let id = ui.node.id
            control.onControlEvent = { [weak self, weak control] handle, value in
                guard let self, !self.closed, let control, self.uis[id] === control, !handle.isEmpty,
                    let data = try? JSONSerialization.data(withJSONObject: value),
                    let payload = String(data: data, encoding: .utf8)
                else { return }
                self.dispatch(id, handle, payload)
            }
        }
        if let checkbox = ui as? CheckBoxComponent {
            let id = ui.node.id
            checkbox.onChange = { [weak self, weak checkbox] checked in
                guard let self, !self.closed, let checkbox, self.uis[id] === checkbox,
                    !checkbox.node.typed.checkBoxProperties.changeAction.isEmpty,
                    let data = try? JSONSerialization.data(withJSONObject: ["checked": checked, "indeterminate": false]
                    ),
                    let payload = String(data: data, encoding: .utf8)
                else { return }
                self.dispatch(id, checkbox.node.typed.checkBoxProperties.changeAction, payload)
            }
        }
        if let input = ui as? TextFieldComponent {
            let id = ui.node.id
            input.onInput = { [weak self, weak input] payload in
                guard let self, !self.closed, let input, self.uis[id] === input,
                    !input.node.typed.textFieldProperties.inputAction.isEmpty,
                    let data = try? JSONSerialization.data(withJSONObject: payload),
                    let json = String(data: data, encoding: .utf8)
                else { return }
                self.dispatch(id, input.node.typed.textFieldProperties.inputAction, json)
            }
        }
        if let imageUI = ui as? ImageComponent {
            let id = ui.node.id
            imageUI.onLoad = { [weak self, weak imageUI] url, bitmap in
                guard let self, !self.closed, let imageUI, self.uis[id] === imageUI,
                    !imageUI.node.typed.imageProperties.loadAction.isEmpty
                else { return }
                let handle = imageUI.node.typed.imageProperties.loadAction
                let payload = try? JSONSerialization.data(withJSONObject: [
                    "url": url,
                    "width": bitmap.cgImage?.width ?? Int(bitmap.size.width * bitmap.scale),
                    "height": bitmap.cgImage?.height ?? Int(bitmap.size.height * bitmap.scale),
                ])
                self.dispatch(id, handle, payload.flatMap { String(data: $0, encoding: .utf8) } ?? "{}")
            }
            imageUI.onError = { [weak self, weak imageUI] url in
                guard let self, !self.closed, let imageUI, self.uis[id] === imageUI,
                    !imageUI.node.typed.imageProperties.errorAction.isEmpty
                else { return }
                let handle = imageUI.node.typed.imageProperties.errorAction
                let payload = try? JSONSerialization.data(withJSONObject: ["url": url])
                self.dispatch(id, handle, payload.flatMap { String(data: $0, encoding: .utf8) } ?? "{}")
            }
        }
        return view
    }

    private func setWindowActive(_ id: String, _ active: Bool) {
        guard let ui = uis[id] else { return }
        if let list = ui as? ListComponent, list.isVirtual {
            list.setWindowActive(active)
        } else if let tabs = ui as? TabsComponent {
            tabs.windowActive = active
        } else {
            for child in ui.node.children { setWindowActive(child, active) }
        }
    }

    private func materializeSubtree(_ id: String) throws -> UIView {
        let target = try ui(id)
        let view = try materialize(target)
        for (index, childID) in target.node.children.enumerated() where (target as? ListComponent)?.isVirtual != true {
            let childView = try materializeSubtree(childID)
            let container = target.childContainer ?? view
            if childView.superview !== container { container.insertSubview(childView, at: index) }
        }
        if target.node.parent.flatMap({ uis[$0] as? ListComponent })?.isVirtual == true {
            view.frame = CGRect(origin: .zero, size: target.node.frame.size)
        } else {
            view.frame = target.node.frame
        }
        target.update(
            styler: styler, interaction: interaction, components: components,
            requiresEventHandle: requiresEventHandle)
        return view
    }

    private func findAncestorScroll(of node: RenderNode) -> ScrollComponent? {
        var ancestorID = node.parent
        while let id = ancestorID, let ancestor = uis[id] {
            if let scroll = ancestor as? ScrollComponent { return scroll }
            ancestorID = ancestor.node.parent
        }
        return nil
    }

    private func isDeferred(_ node: RenderNode) -> Bool {
        var ancestorID = node.parent
        while let id = ancestorID, let ancestor = uis[id] {
            if (ancestor as? ListComponent)?.isVirtual == true { return true }
            ancestorID = ancestor.node.parent
        }
        return false
    }

    public func apply(_ operations: [RenderOperation]) throws {
        try applyBatch { consume, _ in
            for operation in operations { try consume(operation) }
        }
    }

    func apply(_ operations: UnsafeBufferPointer<TXAppleOp>, values: UnsafeBufferPointer<TXAppleValue>) throws {
        try applyBatch { consume, property in
            for op in operations {
                if op.kind == TXAppleProperty {
                    let (id, domain, name, input) = try NativeBatch.property(op, values: values)
                    try property(id, domain, name, input)
                } else {
                    try consume(NativeBatch.operation(op, values: values))
                }
            }
        }
    }

    // The private TemplateView renderer exposes views only. External renderers also
    // maintain the raw property projection used by resolvedNode.
    var retainsSnapshotProperties = true

    private func applyBatch(
        _ visit: (
            (RenderOperation) throws -> Void,
            (String, RenderOperation.Domain, String, PropertyInput) throws -> Void
        ) throws -> Void
    ) throws {
        guard !closed else { throw Failure(message: "Renderer is closed") }
        // Host component callbacks can synchronously apply another batch.
        let nested = applying
        let suspended = nested ? dirtyUIs.map { ($0, $0.dirtyMask) } : []
        if nested {
            for (ui, _) in suspended { ui.dirtyMask = [] }
            dirtyUIs.removeAll(keepingCapacity: true)
        }
        applying = true
        defer {
            for ui in dirtyUIs { ui.dirtyMask = [] }
            dirtyUIs.removeAll(keepingCapacity: true)
            for (ui, mask) in suspended where uis[ui.node.id] === ui {
                ui.dirtyMask = mask
                dirtyUIs.append(ui)
            }
            applying = nested
        }
        func mark(_ ui: Component, _ mask: DirtyMask) {
            if ui.dirtyMask.isEmpty { dirtyUIs.append(ui) }
            ui.dirtyMask.formUnion(mask)
        }
        func property(_ id: String, _ domain: RenderOperation.Domain, _ name: String, _ input: PropertyInput) throws {
            let target = try ui(id)
            let node = target.node
            let update = node.applyProperty(
                domain, name: name, input: input, retainRaw: retainsSnapshotProperties || components.supports(node.type)
            )
            if domain == .props && name == "longPressAction" {
                node.longPressEvent = input.text ?? ""
                mark(target, .event)
            } else if node.type != "View" && node.type != "Row" && node.type != "Column"
                && node.type != "List" && node.type != "Card" && node.type != "Text" && node.type != "RichText"
                && node.type != "Image" && node.type != "Button"
                && !(target is ControlComponent) && !(target is DividerComponent)
            {
                mark(target, [.content, .appearance])
            } else if update == .component {
                mark(target, .content)
            } else if update == .appearance {
                mark(target, .appearance)
            } else if update == .componentAndAppearance {
                mark(target, [.content, .appearance])
            } else if update == .interaction {
                mark(target, .event)
            } else if update == GeneratedUpdate.none {
                return
            } else {
                mark(target, .full)
            }
        }
        try visit(
            { operation in
                switch operation {
                case .create(let id, let type):
                    guard uis[id] == nil else { throw Failure(message: "Duplicate node: \(id)") }
                    let target = Component.create(RenderNode(id, type))
                    uis[id] = target
                    mark(target, .full)
                case .property(let id, let domain, let name, let value):
                    try property(id, domain, name, .owned(value))
                case .event(let id, let handle):
                    let target = try ui(id)
                    target.node.event = handle
                    target.updateEvent(interaction: interaction, requiresEventHandle: requiresEventHandle)
                case .insert(let parentID, let childID, let index):
                    let parentUI = try ui(parentID)
                    let childUI = try ui(childID)
                    let parent = parentUI.node
                    let child = childUI.node
                    guard child.parent == nil, index >= 0, index <= parent.children.count else {
                        throw Failure(message: "Invalid insert")
                    }
                    parent.children.insert(childID, at: index)
                    child.parent = parentID
                    if let tabs = childUI as? TabsComponent {
                        findAncestorScroll(of: tabs.node)?.attachNestedTabs(tabs)
                    }
                    mark(parentUI, .full)
                    mark(childUI, .full)
                    if (parentUI as? ListComponent)?.isVirtual != true
                        && (parentUI.view != nil || !isDeferred(parent))
                    {
                        let parentView = try materialize(parentUI)
                        let childView = try materialize(childUI)
                        let container = parentUI.childContainer ?? parentView
                        container.insertSubview(childView, at: index)
                    }
                case .remove(let parentID, let childID):
                    let parentUI = try ui(parentID)
                    let childUI = try ui(childID)
                    let parent = parentUI.node
                    let child = childUI.node
                    guard child.parent == parentID, let index = parent.children.firstIndex(of: childID) else {
                        throw Failure(message: "Invalid remove")
                    }
                    parent.children.remove(at: index)
                    child.parent = nil
                    uis[childID]?.view?.removeFromSuperview()
                    mark(parentUI, .full)
                    mark(childUI, .full)
                case .delete(let id):
                    let ui = try ui(id)
                    let node = ui.node
                    guard node.parent == nil, node.children.isEmpty else {
                        throw Failure(message: "Delete requires detached leaf")
                    }
                    ui.release()
                    if let view = ui.view {
                        interaction.detach(view)
                        pool.recycle(ui, view: view)
                        ui.view = nil
                    }
                    uis.removeValue(forKey: id)
                    ui.dirtyMask = []
                    if root == id { root = nil }
                case .root(let id):
                    if let root { uis[root]?.view?.removeFromSuperview() }
                    root = id.isEmpty ? nil : id
                    if let root {
                        let ui = try ui(root)
                        guard ui.node.parent == nil else { throw Failure(message: "Root has a parent") }
                        host.addSubview(try materialize(ui))
                    }
                case .layout(let id, let frame):
                    let ui = try ui(id)
                    let node = ui.node
                    let oldFrame = node.frame
                    node.frame = frame
                    if oldFrame != frame, let parent = node.parent,
                        let parentUI = uis[parent],
                        parentUI is ScrollComponent || parentUI is ListComponent || parentUI is TabsComponent
                    {
                        mark(parentUI, .content)
                    }
                    let isTabPage = node.parent.flatMap({ uis[$0] is TabsComponent }) == true
                    if let view = ui.view {
                        if !isTabPage {
                            view.frame =
                                node.parent.flatMap({ uis[$0] as? ListComponent })?.isVirtual == true
                                ? CGRect(origin: .zero, size: frame.size) : frame
                        }
                    } else if !isDeferred(node) {
                        let materialized = try materialize(ui)
                        if !isTabPage { materialized.frame = frame }
                    }
                    if oldFrame.size != frame.size || components.supports(node.type)
                        || (oldFrame.origin != frame.origin && node.typed.boxShadow != nil)
                    {
                        mark(ui, .full)
                    }
                case .size(let size): self.size = size
                }
            }, property)
        for ui in dirtyUIs where ui.dirtyMask.contains(.full) {
            if ui.view == nil && ui.node.parent != nil { continue }
            _ = try materialize(ui)
            ui.update(
                styler: styler, interaction: interaction, components: components,
                requiresEventHandle: requiresEventHandle)
        }
        for ui in dirtyUIs where !ui.dirtyMask.isEmpty && !ui.dirtyMask.contains(.full) {
            _ = try materialize(ui)
            if ui.dirtyMask.contains(.event) {
                ui.updateEvent(interaction: interaction, requiresEventHandle: requiresEventHandle)
            }
            if ui.dirtyMask.contains(.content) { ui.updateComponent(components: components) }
            if ui.dirtyMask.contains(.appearance), let view = ui.view { styler.apply(ui, to: view) }
        }
    }

    public func close() {
        guard !closed else { return }
        closed = true
        for ui in uis.values {
            ui.dirtyMask = []
            ui.release()
        }
        pool.clear()
        interaction.clear()
        uis.removeAll()
        root = nil
        size = .zero
    }
}
