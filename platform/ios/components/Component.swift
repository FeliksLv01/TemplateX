import UIKit

@MainActor
class Component {
    var dirtyMask: DirtyMask = []
    let node: RenderNode
    var view: UIView?
    let border = BorderPainter()
    let shadow = ShadowPainter()

    init(_ node: RenderNode) { self.node = node }

    func makeView(imageLoader: TemplateImageLoader, components: TemplateComponentRegistry) throws -> UIView {
        ContainerView()
    }

    var childContainer: UIView? { view }
    var childFrames: (() -> [CGRect])?

    func updateComponent(components: TemplateComponentRegistry) {}

    func update(
        styler: ViewStyler, interaction: NodeInteraction,
        components: TemplateComponentRegistry, requiresEventHandle: Bool
    ) {
        guard let view else { return }
        updateEvent(interaction: interaction, requiresEventHandle: requiresEventHandle)
        updateComponent(components: components)
        styler.apply(self, to: view)
    }

    func updateEvent(interaction: NodeInteraction, requiresEventHandle: Bool) {
        guard let view else { return }
        interaction.update(view, node: node)
        if let button = view as? UIButton {
            button.isEnabled =
                !node.typed.buttonProperties.disabled
                && (!requiresEventHandle || !node.event.isEmpty || !node.longPressEvent.isEmpty)
        }
    }

    func release() {
        shadow.remove()
        view?.removeFromSuperview()
    }

    static func create(_ node: RenderNode) -> Component {
        switch node.type {
        case "RichText": return RichTextComponent(node)
        case "Text": return TextComponent(node)
        case "Image": return ImageComponent(node)
        case "Divider": return DividerComponent(node)
        case "Switch": return SwitchComponent(node)
        case "Slider": return SliderComponent(node)
        case "CheckBox": return CheckBoxComponent(node)
        case "TextField": return TextFieldComponent(node)
        case "Button": return ButtonComponent(node)
        case "Card": return CardComponent(node)
        case "List": return ListComponent(node)
        case "Scroll": return ScrollComponent(node)
        case "Tabs": return TabsComponent(node)
        case "View", "Row", "Column": return Component(node)
        default: return CustomComponent(node)
        }
    }
}

@MainActor
private final class TextComponent: Component {
    override func makeView(imageLoader: TemplateImageLoader, components: TemplateComponentRegistry) throws -> UIView {
        NativeTextView()
    }

    override func updateComponent(components: TemplateComponentRegistry) {
        (view as? NativeTextView)?.configure(
            node.typed.textProperties, border: border.contentInsets(style: node.typed))
    }
}

@MainActor
final class ImageComponent: Component {
    var onLoad: ((String, UIImage) -> Void)?
    var onError: ((String) -> Void)?

    override func makeView(imageLoader: TemplateImageLoader, components: TemplateComponentRegistry) throws -> UIView {
        let image = NativeImageView(loader: imageLoader)
        image.rendererOwned = true
        return image
    }

    override func updateComponent(components: TemplateComponentRegistry) {
        guard let image = view as? NativeImageView else { return }
        image.onLoad = { [weak self] url, bitmap in self?.onLoad?(url, bitmap) }
        image.onError = { [weak self] url in self?.onError?(url) }
        image.configure(node.typed.imageProperties)
    }

    override func release() {
        (view as? NativeImageView)?.releaseImage()
        super.release()
    }
}

@MainActor
private final class ButtonComponent: Component {
    override func makeView(imageLoader: TemplateImageLoader, components: TemplateComponentRegistry) throws -> UIView {
        let button = UIButton(type: .custom)
        button.backgroundColor = UIColor(red: 0x24 / 255, green: 0x5d / 255, blue: 0x4c / 255, alpha: 1)
        button.setTitleColor(.white, for: .normal)
        button.layer.cornerRadius = 10
        return button
    }

    override func updateComponent(components: TemplateComponentRegistry) {
        guard let button = view as? UIButton else { return }
        let parameters = node.typed.buttonProperties
        button.setTitleColor(UIColor(templateXHex: parameters.color) ?? .white, for: .normal)
        let font = UIFont.systemFont(ofSize: parameters.fontSize, weight: .templateX(parameters.fontWeight))
        let titleChanged = button.title(for: .normal) != parameters.text
        let fontChanged = button.titleLabel?.font != font
        guard titleChanged || fontChanged else { return }
        UIView.performWithoutAnimation {
            if titleChanged { button.setTitle(parameters.text, for: .normal) }
            if fontChanged { button.titleLabel?.font = font }
            button.layoutIfNeeded()
        }
    }
}

@MainActor
private final class CardComponent: Component {
    override var childContainer: UIView? { (view as? NativeCardView)?.contentView }
    override func makeView(imageLoader: TemplateImageLoader, components: TemplateComponentRegistry) throws -> UIView {
        NativeCardView(frame: .zero)
    }
}

@MainActor
final class CustomComponent: Component {
    var onCustomEvent: (@MainActor (String, [String: Any]) -> Void)?

    private var previousProps: [String: TemplateJSONValue] = [:]
    private weak var registry: TemplateComponentRegistry?

    override var childContainer: UIView? {
        guard let view else { return nil }
        return registry?.childContainer(for: node.type, view: view) ?? view
    }

    override func makeView(imageLoader: TemplateImageLoader, components: TemplateComponentRegistry) throws -> UIView {
        registry = components
        let initialKeys = Set(node.props.keys)
        let input = node.makeComponentInput(changedProps: initialKeys, emitEvent: dispatchEvent)
        guard let view = components.create(input) else {
            throw NativeRenderer.Failure(message: "Missing native component: \(node.type)")
        }
        previousProps = node.props
        return view
    }

    override func updateComponent(components: TemplateComponentRegistry) {
        guard let view else { return }
        registry = components
        let changed = diffProps(previous: previousProps, current: node.props)
        previousProps = node.props
        let input = node.makeComponentInput(changedProps: changed, emitEvent: dispatchEvent)
        components.update(view, node: input)
    }

    override func release() {
        if let view {
            registry?.destroy(view, type: node.type)
        }
        onCustomEvent = nil
        previousProps.removeAll()
        super.release()
    }

    private func dispatchEvent(_ name: String, _ payload: [String: Any]) {
        onCustomEvent?(name, payload)
    }

    private func diffProps(
        previous: [String: TemplateJSONValue], current: [String: TemplateJSONValue]
    ) -> Set<String> {
        var changed: Set<String> = []
        for (key, value) in current where previous[key] != value {
            changed.insert(key)
        }
        for key in previous.keys where current[key] == nil {
            changed.insert(key)
        }
        return changed
    }
}

@MainActor
final class ViewReusePool: NSObject {
    private struct Entry {
        let previousID: String
        let view: UIView
    }
    private var buckets: [String: [Entry]] = [:]

    override init() {
        super.init()
        NotificationCenter.default.addObserver(
            self, selector: #selector(clear), name: UIApplication.didReceiveMemoryWarningNotification, object: nil)
    }

    @objc func clear() { buckets.removeAll() }

    func take(for node: RenderNode) -> UIView? {
        // A delete followed by recreation of the same key starts a new view lifetime.
        guard let index = buckets[node.type]?.lastIndex(where: { $0.previousID != node.id }) else { return nil }
        return buckets[node.type]?.remove(at: index).view
    }

    func recycle(_ ui: Component, view: UIView) {
        switch ui.node.type {
        case "View", "Row", "Column", "Text", "Image", "Card": break
        default: return
        }
        guard buckets[ui.node.type, default: []].count < 32 else { return }
        ui.border.remove()
        reset(view)
        if let card = view as? NativeCardView {
            reset(card.contentView)
            card.resetForReuse()
        } else if let image = view as? NativeImageView {
            image.resetForReuse()
        } else {
            for child in view.subviews { child.removeFromSuperview() }
            (view as? NativeTextView)?.resetForReuse()
        }
        buckets[ui.node.type, default: []].append(Entry(previousID: ui.node.id, view: view))
    }

    private func reset(_ view: UIView) {
        for gesture in view.gestureRecognizers ?? [] { view.removeGestureRecognizer(gesture) }
        view.layer.removeAllAnimations()
        view.transform = .identity
        view.bounds = .zero
        view.frame = .zero
        view.alpha = 1
        view.layer.opacity = 1
        view.isHidden = false
        view.isUserInteractionEnabled = true
        view.backgroundColor = .clear
        view.clipsToBounds = false
        view.layer.mask = nil
        view.layer.cornerRadius = 0
        view.layer.borderWidth = 0
        view.layer.borderColor = nil
        view.layer.shadowPath = nil
        view.layer.shadowColor = nil
        view.layer.shadowRadius = 3
        view.layer.shadowOffset = CGSize(width: 0, height: -3)
        view.layer.shadowOpacity = 0
        view.isAccessibilityElement = false
        view.accessibilityIdentifier = nil
        view.accessibilityLabel = nil
        view.accessibilityValue = nil
        view.accessibilityHint = nil
        view.accessibilityTraits = []
    }
}
