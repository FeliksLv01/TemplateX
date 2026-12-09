import SDWebImage
import TemplateX
import UIKit

@MainActor
private final class SDImageTask: TemplateImageLoadTask {
    private let operation: SDWebImageOperation?

    init(_ operation: SDWebImageOperation?) { self.operation = operation }
    func cancel() { operation?.cancel() }
}

@MainActor
final class SDWebImageLoader: TemplateImageLoader {
    func load(_ url: String, completion: @escaping @MainActor (UIImage?) -> Void) -> TemplateImageLoadTask? {
        if url.hasPrefix("asset://") {
            let name = String(url.dropFirst(8))
            guard name.range(of: "^[a-z0-9-]+\\.png$", options: .regularExpression) != nil,
                let file = Bundle.main.url(forResource: String(name.dropLast(4)), withExtension: "png")
            else {
                completion(nil)
                return nil
            }
            completion(UIImage(contentsOfFile: file.path))
            return nil
        }
        guard let remote = URL(string: url), remote.scheme?.lowercased() == "https" else {
            completion(nil)
            return nil
        }
        let operation = SDWebImageManager.shared.loadImage(with: remote, options: [], progress: nil) {
            image, _, error, _, finished, _ in
            guard finished else { return }
            Task { @MainActor in completion(error == nil ? image : nil) }
        }
        return SDImageTask(operation)
    }
}
