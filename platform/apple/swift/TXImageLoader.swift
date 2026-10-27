import UIKit

@MainActor
public protocol TXImageLoadTask {
    func cancel()
}

@MainActor
public protocol TXImageLoader {
    func load(_ url: String, completion: @escaping @MainActor (UIImage?) -> Void) -> TXImageLoadTask?
}
