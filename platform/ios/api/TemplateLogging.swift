@_implementationOnly import TemplateXCore

public enum TemplateLogLevel: Sendable {
    case warning
    case error
}

private final class LogContext: Sendable {
    let callback: @Sendable (TemplateLogLevel, String) -> Void

    init(_ callback: @escaping @Sendable (TemplateLogLevel, String) -> Void) {
        self.callback = callback
    }
}

public enum TemplateLogging {
    /// Replaces the process-wide host callback. Pass nil to disable; no default output.
    /// Called synchronously on emitting threads, possibly concurrently. Do not block
    /// or access UI. Replacement does not wait for in-flight callbacks to finish.
    /// Returns false on native registration failure; the previous callback stays active.
    @discardableResult
    public static func setLogCallback(_ callback: (@Sendable (TemplateLogLevel, String) -> Void)?) -> Bool {
        guard let callback else { return TemplateXSetLogCallback(nil, nil, nil) != 0 }
        let context = Unmanaged.passRetained(LogContext(callback)).toOpaque()
        // The C boundary consumes this retain even when registration fails.
        return TemplateXSetLogCallback(
            context,
            { context, level, message, length in
                guard let context else { return }
                let host = Unmanaged<LogContext>.fromOpaque(context).takeUnretainedValue()
                let bytes = UnsafeRawBufferPointer(start: message, count: length)
                host.callback(level == 1 ? .warning : .error, String(decoding: bytes, as: UTF8.self))
            },
            { context in
                guard let context else { return }
                Unmanaged<LogContext>.fromOpaque(context).release()
            }) != 0
    }
}
