import Foundation

@_implementationOnly import CxxStdlib
@_implementationOnly import TemplateXCore

@_spi(Testing)
@MainActor
public final class TemplateSynchronousEngine {
    public static var textMeasurementCacheHits: Int { TextMeasureCache.shared.hitCount }

    public init() {}
    private var runtime = templatex.Runtime()
    private let decoder = JSONDecoder()
    private var appliedTheme = ""

    private func synchronizeTheme() throws {
        let json = TemplateConfiguration.themeJSON
        if appliedTheme != json {
            _ = try checked(runtime.updateTheme(std.string(json)))
            appliedTheme = json
        }
    }

    private struct EngineError: Decodable, LocalizedError {
        let error: String
        var errorDescription: String? { error }
    }

    private func checked(_ response: std.string) throws -> Data {
        let data = Data(String(response).utf8)
        if let failure = try? decoder.decode(EngineError.self, from: data) {
            throw failure
        }
        return data
    }

    public func load(_ json: String) throws {
        try synchronizeTheme()
        _ = try checked(runtime.load(std.string(json)))
    }

    public func registerComponent(_ manifest: String) throws {
        _ = try checked(runtime.registerComponent(std.string(manifest)))
    }

    public func updateData(_ patch: String) throws {
        try synchronizeTheme()
        _ = try checked(runtime.updateData(std.string(patch)))
    }
    public func setListWindow(_ id: String, first: Int, count: Int) throws {
        try synchronizeTheme()
        guard first >= 0, count >= 0 else { throw EngineError(error: "invalid list window") }
        _ = try checked(runtime.setListWindow(std.string(id), first, count))
    }

    public func dispatch(_ handle: String, payload: String = "{}") throws {
        try synchronizeTheme()
        _ = try checked(runtime.dispatch(std.string(handle), std.string(payload)))
    }

    public func render(width: CGFloat) throws -> TemplateRenderSnapshot {
        try synchronizeTheme()
        return try decoder.decode(
            TemplateRenderSnapshot.self,
            from: checked(
                runtime.renderTyped(
                    Float(width),
                    txMeasureText)))
    }
}
