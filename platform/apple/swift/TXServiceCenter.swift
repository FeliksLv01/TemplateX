import OSLog
import UIKit

public protocol TXLogService: Sendable {
    func log(level: TXLogLevel, message: String)
}

public struct TXConsoleLogService: TXLogService {
    private let logger = Logger(subsystem: "com.templatex", category: "TemplateX")

    public init() {}

    public func log(level: TXLogLevel, message: String) {
        switch level {
        case .warning: logger.warning("\(message, privacy: .public)")
        case .error: logger.error("\(message, privacy: .public)")
        }
    }
}

public protocol TXMonitorService: Sendable {
    func onMetric(name: String, durationMs: Double, tags: [String: String])
    func onError(domain: String, message: String, context: [String: String])
}

@MainActor
public final class TXServiceCenter {
    public static let shared = TXServiceCenter()
    public private(set) var imageLoader: (any TXImageLoader)?
    public private(set) var logger: (any TXLogService)?
    public private(set) var monitor: (any TXMonitorService)?

    public func register(imageLoader: (any TXImageLoader)?) { self.imageLoader = imageLoader }

    @discardableResult
    public func register(logger: (any TXLogService)?) -> Bool {
        let callback: (@Sendable (TXLogLevel, String) -> Void)?
        if let logger {
            callback = { logger.log(level: $0, message: $1) }
        } else {
            callback = nil
        }
        guard TXLogging.setLogCallback(callback) else { return false }
        self.logger = logger
        return true
    }

    public func register(monitor: (any TXMonitorService)?) { self.monitor = monitor }

    public func reset() {
        imageLoader = nil
        monitor = nil
        register(logger: nil)
    }
}

@MainActor
final class TXNoOpImageLoader: TXImageLoader {
    static let shared = TXNoOpImageLoader()
    private var warned = false

    func load(_ url: String, completion: @escaping @MainActor (UIImage?) -> Void) -> TXImageLoadTask? {
        if !warned {
            warned = true
            TXServiceCenter.shared.logger?.log(level: .warning, message: "No image loader registered")
        }
        completion(nil)
        return nil
    }
}
