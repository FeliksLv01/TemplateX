import UIKit

public struct TemplateImageRequest {
    public let url: String
    public let targetSize: CGSize?
    public let contentMode: UIView.ContentMode?
    public let placeholder: String?

    public init(
        url: String, targetSize: CGSize? = nil, contentMode: UIView.ContentMode? = nil, placeholder: String? = nil
    ) {
        self.url = url
        self.targetSize = targetSize
        self.contentMode = contentMode
        self.placeholder = placeholder
    }
}

@MainActor
public protocol TemplateImageLoadTask {
    func cancel()
}

@MainActor
public protocol TemplateImageLoader {
    func load(_ url: String, completion: @escaping @MainActor (UIImage?) -> Void) -> TemplateImageLoadTask?
    func load(_ request: TemplateImageRequest, completion: @escaping @MainActor (UIImage?) -> Void)
        -> TemplateImageLoadTask?
}

extension TemplateImageLoader {
    public func load(_ request: TemplateImageRequest, completion: @escaping @MainActor (UIImage?) -> Void)
        -> TemplateImageLoadTask?
    {
        load(request.url, completion: completion)
    }
}
