import UIKit

@MainActor
public final class NativeImageView: UIView {
    var rendererOwned = false
    var onLoad: ((String, UIImage) -> Void)?
    var onError: ((String) -> Void)?
    private let loader: TemplateImageLoader
    private var task: TemplateImageLoadTask?
    private var placeholderTask: TemplateImageLoadTask?
    private var currentURL: String?
    private var currentPlaceholder: String?
    private var generation = 0
    private var fit: ImageFit = .fill
    public private(set) var image: UIImage? {
        didSet {
            contentImageView.image = image
            updateContentMode()
        }
    }
    private lazy var contentImageView: UIImageView = {
        let view = UIImageView(frame: .zero)
        view.clipsToBounds = true
        return view
    }()
    private let contentMask = CAShapeLayer()
    private var borderInsets = UIEdgeInsets.zero
    private var contentClipPath: CGPath?

    public init(loader: TemplateImageLoader) {
        self.loader = loader
        super.init(frame: .zero)
        clipsToBounds = true
        addSubview(contentImageView)
    }

    required init?(coder: NSCoder) { nil }

    func configure(_ parameters: GeneratedImageProperties) {
        configure(
            url: parameters.url,
            placeholder: parameters.placeholder,
            description: parameters.description,
            fit: parameters.fit)
    }

    public func configure(_ node: TemplateRenderSnapshot.Node) {
        configure(
            url: node.url, placeholder: node.placeholder, description: node.description,
            fit: node.fit.flatMap(ImageFit.init(rawValue:)) ?? .fill)
    }

    private func configure(url: String?, placeholder: String?, description: String?, fit: ImageFit) {
        isAccessibilityElement = !(description ?? "").isEmpty
        accessibilityLabel = description
        self.fit = fit
        updateContentMode()
        guard currentURL != url || currentPlaceholder != placeholder else { return }
        generation += 1
        let requestGeneration = generation
        task?.cancel()
        placeholderTask?.cancel()
        task = nil
        placeholderTask = nil
        image = nil
        currentURL = url
        currentPlaceholder = placeholder
        let size = bounds.inset(by: borderInsets).size
        func request(_ url: String, placeholder: String? = nil) -> TemplateImageRequest {
            TemplateImageRequest(
                url: url, targetSize: size.width > 0 && size.height > 0 ? size : nil,
                contentMode: contentImageView.contentMode, placeholder: placeholder)
        }
        if let placeholder, !placeholder.isEmpty {
            placeholderTask = loader.load(request(placeholder)) { [weak self] image in
                guard let self, self.generation == requestGeneration, self.image == nil else { return }
                self.image = image
            }
        }
        guard let url, !url.isEmpty else { return }
        task = loader.load(request(url, placeholder: placeholder)) { [weak self] image in
            guard let self, self.generation == requestGeneration else { return }
            if let image {
                self.image = image
                self.placeholderTask?.cancel()
                self.placeholderTask = nil
                self.onLoad?(url, image)
            } else {
                self.onError?(url)
            }
            self.updateContentMode()
        }
    }

    private func updateContentMode() {
        switch fit {
        case .contain: contentImageView.contentMode = .scaleAspectFit
        case .cover: contentImageView.contentMode = .scaleAspectFill
        case .none: contentImageView.contentMode = .center
        case .scaleDown:
            contentImageView.contentMode =
                (image?.size.width ?? 0) <= contentImageView.bounds.width
                    && (image?.size.height ?? 0) <= contentImageView.bounds.height
                ? .center : .scaleAspectFit
        case .fill: contentImageView.contentMode = .scaleToFill
        }
    }

    func configureBorder(insets: UIEdgeInsets, contentPath: CGPath) {
        borderInsets = insets
        var translation = CGAffineTransform(translationX: -insets.left, y: -insets.top)
        contentClipPath = contentPath.copy(using: &translation)
        setNeedsLayout()
    }

    public override func layoutSubviews() {
        super.layoutSubviews()
        contentImageView.frame = bounds.inset(by: borderInsets)
        contentMask.frame = contentImageView.bounds
        contentMask.path = contentClipPath
        contentImageView.layer.mask = contentMask
        if fit == .scaleDown { updateContentMode() }
    }

    public override func didMoveToWindow() {
        super.didMoveToWindow()
        if window == nil && !rendererOwned { releaseImage() }
    }

    func resetForReuse() {
        onLoad = nil
        onError = nil
        fit = .fill
        borderInsets = .zero
        contentClipPath = nil
        contentMask.path = nil
        contentImageView.layer.mask = nil
        contentImageView.frame = .zero
        for child in subviews where child !== contentImageView { child.removeFromSuperview() }
        updateContentMode()
    }

    func releaseImage() {
        generation += 1
        task?.cancel()
        placeholderTask?.cancel()
        task = nil
        placeholderTask = nil
        currentURL = nil
        currentPlaceholder = nil
        image = nil
    }
}
