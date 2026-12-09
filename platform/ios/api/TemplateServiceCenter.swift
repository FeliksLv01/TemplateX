import OSLog
import UIKit

public protocol TemplateLogService: Sendable {
    func log(level: TemplateLogLevel, message: String)
}

public struct TemplateConsoleLogService: TemplateLogService {
    private let logger = Logger(subsystem: "com.templatex", category: "TemplateX")

    public init() {}

    public func log(level: TemplateLogLevel, message: String) {
        switch level {
        case .warning: logger.warning("\(message, privacy: .public)")
        case .error: logger.error("\(message, privacy: .public)")
        }
    }
}

public protocol TemplateMonitorService: Sendable {
    func onMetric(name: String, durationMs: Double, tags: [String: String])
    func onError(domain: String, message: String, context: [String: String])
}

@MainActor
public final class TemplateServiceCenter {
    public static let shared = TemplateServiceCenter()
    public private(set) var imageLoader: (any TemplateImageLoader)?
    public private(set) var logger: (any TemplateLogService)?
    public private(set) var monitor: (any TemplateMonitorService)?
    public private(set) var components = TemplateComponentRegistry()

    public func register(imageLoader: (any TemplateImageLoader)?) { self.imageLoader = imageLoader }

    public func register(component manifest: String, factory: TemplateComponentRegistry.Factory) throws {
        try components.register(manifest, factory: factory)
    }

    public func register(components: TemplateComponentRegistry) {
        self.components = components
    }

    @discardableResult
    public func register(logger: (any TemplateLogService)?) -> Bool {
        let callback: (@Sendable (TemplateLogLevel, String) -> Void)?
        if let logger {
            callback = { logger.log(level: $0, message: $1) }
        } else {
            callback = nil
        }
        guard TemplateLogging.setLogCallback(callback) else { return false }
        self.logger = logger
        return true
    }

    public func register(monitor: (any TemplateMonitorService)?) { self.monitor = monitor }

    public func reset() {
        imageLoader = nil
        monitor = nil
        components = TemplateComponentRegistry()
        register(logger: nil)
    }
}

@MainActor
final class NoOpImageLoader: TemplateImageLoader {
    static let shared = NoOpImageLoader()
    private var warned = false

    func load(_ url: String, completion: @escaping @MainActor (UIImage?) -> Void) -> TemplateImageLoadTask? {
        if !warned {
            warned = true
            TemplateServiceCenter.shared.logger?.log(level: .warning, message: "No image loader registered")
        }
        completion(nil)
        return nil
    }
}
