import UIKit

public struct TXImageRequest {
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
public protocol TXImageLoadTask {
    func cancel()
}

@MainActor
public protocol TXImageLoader {
    func load(_ url: String, completion: @escaping @MainActor (UIImage?) -> Void) -> TXImageLoadTask?
    func load(_ request: TXImageRequest, completion: @escaping @MainActor (UIImage?) -> Void) -> TXImageLoadTask?
}

extension TXImageLoader {
    public func load(_ request: TXImageRequest, completion: @escaping @MainActor (UIImage?) -> Void) -> TXImageLoadTask?
    {
        load(request.url, completion: completion)
    }
}
