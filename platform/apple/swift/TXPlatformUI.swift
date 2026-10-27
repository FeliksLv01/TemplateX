import UIKit

@MainActor
class TXPlatformUI {
    let node: TXRenderNode
    var view: UIView?
    let border = TXBorderPainter()
    let shadow = TXShadowPainter()

    init(_ node: TXRenderNode) { self.node = node }

    func makeView(imageLoader: TXImageLoader, components: TXNativeComponentRegistry) throws -> UIView {
        TXContainerView()
    }

    var childContainer: UIView? { view }
    var childFrames: (() -> [CGRect])?

    func updateComponent(components: TXNativeComponentRegistry) {}

    func update(
        styler: TXViewStyler, interaction: TXNodeInteraction,
        components: TXNativeComponentRegistry, requiresEventHandle: Bool
    ) {
        guard let view else { return }
        updateEvent(interaction: interaction, requiresEventHandle: requiresEventHandle)
        updateComponent(components: components)
        styler.apply(self, to: view)
    }

    func updateEvent(interaction: TXNodeInteraction, requiresEventHandle: Bool) {
        guard let view else { return }
        interaction.update(view, node: node)
        if let button = view as? UIButton {
            button.isEnabled = !node.typed.buttonProperties.disabled && (!requiresEventHandle || !node.event.isEmpty)
        }
    }

    func release() {
        shadow.remove()
        view?.removeFromSuperview()
    }

    static func create(_ node: TXRenderNode) -> TXPlatformUI {
        switch node.type {
        case "Text": return TXTextUI(node)
        case "Image": return TXImageUI(node)
        case "CheckBox": return TXCheckBoxUI(node)
        case "TextField": return TXTextFieldUI(node)
        case "Button": return TXButtonUI(node)
        case "Card": return TXCardUI(node)
        case "List": return TXListUI(node)
        case "Scroll": return TXScrollUI(node)
        case "View", "Row", "Column": return TXPlatformUI(node)
        default: return TXCustomUI(node)
        }
    }
}

@MainActor
private final class TXTextUI: TXPlatformUI {
    override func makeView(imageLoader: TXImageLoader, components: TXNativeComponentRegistry) throws -> UIView {
        TXNativeTextView()
    }

    override func updateComponent(components: TXNativeComponentRegistry) {
        (view as? TXNativeTextView)?.configure(
            node.typed.textProperties, border: border.contentInsets(style: node.typed))
    }
}

@MainActor
final class TXImageUI: TXPlatformUI {
    var onLoad: ((String, UIImage) -> Void)?
    var onError: ((String) -> Void)?

    override func makeView(imageLoader: TXImageLoader, components: TXNativeComponentRegistry) throws -> UIView {
        let image = TXNativeImageView(loader: imageLoader)
        image.rendererOwned = true
        return image
    }

    override func updateComponent(components: TXNativeComponentRegistry) {
        guard let image = view as? TXNativeImageView else { return }
        image.onLoad = { [weak self] url, bitmap in self?.onLoad?(url, bitmap) }
        image.onError = { [weak self] url in self?.onError?(url) }
        image.configure(node.typed.imageProperties)
    }

    override func release() {
        (view as? TXNativeImageView)?.releaseImage()
        super.release()
    }
}

@MainActor
private final class TXButtonUI: TXPlatformUI {
    override func makeView(imageLoader: TXImageLoader, components: TXNativeComponentRegistry) throws -> UIView {
        let button = UIButton(type: .custom)
        button.backgroundColor = UIColor(red: 0x24 / 255, green: 0x5d / 255, blue: 0x4c / 255, alpha: 1)
        button.setTitleColor(.white, for: .normal)
        button.layer.cornerRadius = 10
        return button
    }

    override func updateComponent(components: TXNativeComponentRegistry) {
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
private final class TXCardUI: TXPlatformUI {
    override var childContainer: UIView? { (view as? TXNativeCardView)?.contentView }
    override func makeView(imageLoader: TXImageLoader, components: TXNativeComponentRegistry) throws -> UIView {
        TXNativeCardView(frame: .zero)
    }
}

@MainActor
private final class TXCustomUI: TXPlatformUI {
    override func makeView(imageLoader: TXImageLoader, components: TXNativeComponentRegistry) throws -> UIView {
        guard let view = components.create(node.componentInput) else {
            throw TXNativeRenderer.Failure(message: "Missing native component: \(node.type)")
        }
        return view
    }

    override func updateComponent(components: TXNativeComponentRegistry) {
        guard let view else { return }
        components.update(view, node: node.componentInput)
    }
}
