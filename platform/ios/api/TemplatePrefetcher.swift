import UIKit

@_implementationOnly import TemplateXCore

@MainActor
public enum TemplatePrefetcher {
    public struct Request {
        public let key: String?
        public let json: String
        public let width: CGFloat
        public let initialListCount: Int

        public init(key: String? = nil, json: String, width: CGFloat, initialListCount: Int = 16) {
            self.key = key
            self.json = json
            self.width = width
            self.initialListCount = initialListCount
        }
    }

    private static let queue = DispatchQueue(label: "com.templatex.prefetch", qos: .userInitiated)
    private static let memoryWarning = NotificationCenter.default.addObserver(
        forName: UIApplication.didReceiveMemoryWarningNotification, object: nil, queue: nil
    ) { _ in TXAppleClearPrefetch() }

    public static func prefetch(
        key: String? = nil, json: String, width: CGFloat, initialListCount: Int = 16,
        completion: ((Bool) -> Void)? = nil
    ) {
        _ = memoryWarning
        guard initialListCount >= 0 else {
            completion?(false)
            return
        }
        let theme = TemplateConfiguration.themeJSON
        let ticket = TXAppleReservePrefetch(key, json)
        queue.async {
            let ready = TXApplePrepare(key, ticket, json, Float(width), initialListCount, theme, txMeasureText)
            DispatchQueue.main.async { completion?(ready) }
        }
    }

    public static func prefetch(
        key: String? = nil, template: Data, data: String, width: CGFloat, initialListCount: Int = 16,
        completion: ((Bool) -> Void)? = nil
    ) {
        _ = memoryWarning
        guard initialListCount >= 0 else {
            completion?(false)
            return
        }
        let theme = TemplateConfiguration.themeJSON
        let ticket = template.withUnsafeBytes { TXAppleReserveBinary(key, $0.baseAddress, $0.count, data) }
        queue.async {
            let ready = template.withUnsafeBytes {
                TXApplePrepareBinary(
                    key, ticket, $0.baseAddress, $0.count, data, Float(width), initialListCount, theme, txMeasureText)
            }
            DispatchQueue.main.async { completion?(ready) }
        }
    }

    public static func prefetch(_ requests: [Request], completion: (([Bool]) -> Void)? = nil) {
        let group = DispatchGroup()
        var results = Array(repeating: false, count: requests.count)
        for (index, request) in requests.prefix(20).enumerated() {
            group.enter()
            prefetch(
                key: request.key, json: request.json, width: request.width, initialListCount: request.initialListCount
            ) {
                results[index] = $0
                group.leave()
            }
        }
        group.notify(queue: .main) { completion?(results) }
    }

    public static func cancel(key: String) { TXAppleCancelPrefetch(key) }
    public static func clear() { TXAppleClearPrefetch() }
}
