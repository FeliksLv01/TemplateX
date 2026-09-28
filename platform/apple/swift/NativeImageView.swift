import UIKit

@MainActor
public protocol ImageLoadTask {
    func cancel()
}

@MainActor
public protocol ImageLoader {
    func load(_ url: String, completion: @escaping @MainActor (UIImage?) -> Void) -> ImageLoadTask?
}

@MainActor
public final class NativeImageView: UIImageView {
    var rendererOwned = false
    private let loader: ImageLoader
    private var task: ImageLoadTask?
    private var currentURL: String?
    private var generation = 0
    private var fit = "fill"

    public init(loader: ImageLoader) {
        self.loader = loader
        super.init(frame: .zero)
        clipsToBounds = true
    }

    required init?(coder: NSCoder) { nil }

    public func configure(_ node: DocumentSnapshot.Node) {
        isAccessibilityElement = !(node.description ?? "").isEmpty
        accessibilityLabel = node.description
        fit = node.fit ?? "fill"
        updateContentMode()
        guard currentURL != node.url else { return }
        generation += 1
        let requestGeneration = generation
        task?.cancel()
        task = nil
        image = nil
        currentURL = node.url
        guard let url = node.url, !url.isEmpty else { return }
        task = loader.load(url) { [weak self] image in
            guard let self, self.generation == requestGeneration else { return }
            self.image = image
            self.updateContentMode()
        }
    }

    private func updateContentMode() {
        switch fit {
        case "contain": contentMode = .scaleAspectFit
        case "cover": contentMode = .scaleAspectFill
        case "none": contentMode = .center
        case "scaleDown":
            contentMode = (image?.size.width ?? 0) <= bounds.width && (image?.size.height ?? 0) <= bounds.height
                ? .center : .scaleAspectFit
        default: contentMode = .scaleToFill
        }
    }

    public override func layoutSubviews() {
        super.layoutSubviews()
        if fit == "scaleDown" { updateContentMode() }
    }

    public override func didMoveToWindow() {
        super.didMoveToWindow()
        if window == nil && !rendererOwned { releaseImage() }
    }

    func releaseImage() {
        generation += 1
        task?.cancel()
        task = nil
        currentURL = nil
        image = nil
    }
}
