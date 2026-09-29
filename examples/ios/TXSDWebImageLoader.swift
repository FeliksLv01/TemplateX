import UIKit
import SDWebImage
import TemplateXApple

@MainActor
private final class TXSDImageTask: TXImageLoadTask {
    private let operation: SDWebImageOperation?

    init(_ operation: SDWebImageOperation?) { self.operation = operation }
    func cancel() { operation?.cancel() }
}

@MainActor
final class TXSDWebImageLoader: TXImageLoader {
    func load(_ url: String, completion: @escaping @MainActor (UIImage?) -> Void) -> TXImageLoadTask? {
        guard let remote = URL(string: url), remote.scheme?.lowercased() == "https" else {
            completion(nil)
            return nil
        }
        let operation = SDWebImageManager.shared.loadImage(with: remote, options: [], progress: nil) {
            image, _, error, _, finished, _ in
            guard finished else { return }
            Task { @MainActor in completion(error == nil ? image : nil) }
        }
        return TXSDImageTask(operation)
    }
}
