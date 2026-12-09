import UIKit

@MainActor
public final class TemplateView: UIView {
    private var templateRender: TemplateRender!
    private lazy var contentView: UIView = {
        let view = UIView(frame: bounds)
        view.autoresizingMask = [.flexibleWidth, .flexibleHeight]
        return view
    }()

    public var onAction: ((TemplateActionEvent) -> Void)? {
        get { templateRender.engine.onAction }
        set { templateRender.engine.onAction = newValue }
    }
    public func registerActionHandler(_ type: String, handler: @escaping (TemplateActionEvent) -> Void) {
        templateRender.engine.registerActionHandler(type, handler: handler)
    }

    public var onRendered: ((CGSize) -> Void)?
    public var onError: ((String) -> Void)?
    public var renderedSize: CGSize { templateRender?.size ?? .zero }
    public var isClosed: Bool { templateRender?.isClosed ?? true }

    public init(
        frame: CGRect = .zero, imageLoader: TemplateImageLoader? = nil,
        components: TemplateComponentRegistry? = nil
    ) {
        super.init(frame: frame)
        addSubview(contentView)
        templateRender = TemplateRender(
            host: contentView,
            imageLoader: imageLoader ?? TemplateServiceCenter.shared.imageLoader ?? NoOpImageLoader.shared,
            components: components)
        templateRender.onRendered = { [weak self] size in
            guard let self else { return }
            self.invalidateIntrinsicContentSize()
            self.onRendered?(size)
        }
        templateRender.onError = { [weak self] message in
            guard let self else { return }
            if self.isClosed { self.invalidateIntrinsicContentSize() }
            self.onError?(message)
        }
    }

    @available(*, unavailable)
    required init?(coder: NSCoder) { fatalError("Use init(frame:imageLoader:components:)") }

    public override var intrinsicContentSize: CGSize {
        CGSize(width: UIView.noIntrinsicMetric, height: renderedSize.height)
    }

    public override func layoutSubviews() {
        super.layoutSubviews()
        contentView.frame = bounds
        templateRender?.resize(bounds.width)
    }

    public func loadTemplate(_ input: String) { loadTemplate(input, prefetchKey: nil) }
    public func loadTemplate(_ input: String, prefetchKey: String? = nil) {
        templateRender.loadTemplate(input, width: bounds.width, prefetchKey: prefetchKey)
    }
    public func loadBinaryTemplate(_ template: Data, data: String, prefetchKey: String? = nil) {
        templateRender.loadBinaryTemplate(template, data: data, width: bounds.width, prefetchKey: prefetchKey)
    }
    public func applyListEdit(_ edit: String) { templateRender.applyListEdit(edit) }
    public func updateData(_ patch: String) { templateRender.updateData(patch) }

    public func registerComponent(_ manifest: String, factory: TemplateComponentRegistry.Factory) throws {
        try templateRender.registerComponent(manifest, factory: factory)
    }

    public func registerCatalogComponent(_ name: String, factory: TemplateComponentRegistry.Factory) throws {
        try templateRender.registerCatalogComponent(name, factory: factory)
    }

    public func view(for id: String) -> UIView? { templateRender.view(for: id) }

    public func close() {
        onRendered = nil
        onError = nil
        templateRender.close()
        invalidateIntrinsicContentSize()
    }

    deinit {
        MainActor.assumeIsolated { templateRender?.close() }
    }
}
