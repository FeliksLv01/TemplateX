import UIKit

@MainActor
public protocol TXImageLoadTask {
    func cancel()
}

@MainActor
public protocol TXImageLoader {
    func load(_ url: String, completion: @escaping @MainActor (UIImage?) -> Void) -> TXImageLoadTask?
}

@MainActor
private final class HTTPImageTask: TXImageLoadTask {
    private let request: URLSessionDataTask
    init(_ request: URLSessionDataTask) { self.request = request }
    func cancel() { request.cancel() }
}

@MainActor
public final class TXHTTPSImageLoader: TXImageLoader {
    public init() {}

    public func load(_ url: String, completion: @escaping @MainActor (UIImage?) -> Void) -> TXImageLoadTask? {
        guard let remote = URL(string: url), remote.scheme?.lowercased() == "https" else {
            completion(nil)
            return nil
        }
        let request = URLSession.shared.dataTask(with: remote) { data, response, error in
            let valid = error == nil && (response as? HTTPURLResponse)?.statusCode == 200 &&
                response?.mimeType?.lowercased().hasPrefix("image/") == true &&
                (data?.count ?? 0) <= 12 * 1024 * 1024
            let decoded = valid ? data.flatMap(UIImage.init(data:)) : nil
            Task { @MainActor in completion(decoded) }
        }
        request.resume()
        return HTTPImageTask(request)
    }
}

@MainActor
public final class TXNativeImageView: UIImageView {
    var rendererOwned = false
    var onLoad: ((String, UIImage) -> Void)?
    var onError: ((String) -> Void)?
    private let loader: TXImageLoader
    private var task: TXImageLoadTask?
    private var placeholderTask: TXImageLoadTask?
    private var currentURL: String?
    private var currentPlaceholder: String?
    private var generation = 0
    private var fit = "fill"

    public init(loader: TXImageLoader) {
        self.loader = loader
        super.init(frame: .zero)
        clipsToBounds = true
    }

    required init?(coder: NSCoder) { nil }

    public func configure(_ node: TXDocumentSnapshot.Node) {
        isAccessibilityElement = !(node.description ?? "").isEmpty
        accessibilityLabel = node.description
        fit = node.fit ?? "fill"
        updateContentMode()
        guard currentURL != node.url || currentPlaceholder != node.placeholder else { return }
        generation += 1
        let requestGeneration = generation
        task?.cancel()
        placeholderTask?.cancel()
        task = nil
        placeholderTask = nil
        image = nil
        currentURL = node.url
        currentPlaceholder = node.placeholder
        if let placeholder = node.placeholder, !placeholder.isEmpty {
            placeholderTask = loader.load(placeholder) { [weak self] image in
                guard let self, self.generation == requestGeneration, self.image == nil else { return }
                self.image = image
            }
        }
        guard let url = node.url, !url.isEmpty else { return }
        task = loader.load(url) { [weak self] image in
            guard let self, self.generation == requestGeneration else { return }
            if let image {
                self.image = image
                self.placeholderTask?.cancel()
                self.placeholderTask = nil
                self.onLoad?(url, image)
            } else { self.onError?(url) }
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
        placeholderTask?.cancel()
        task = nil
        placeholderTask = nil
        currentURL = nil
        currentPlaceholder = nil
        image = nil
    }
}
