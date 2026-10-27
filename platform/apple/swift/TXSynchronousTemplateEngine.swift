import Foundation

@_implementationOnly import CxxStdlib
@_implementationOnly import TemplateXCore

public enum TXJSONValue: Decodable {
    case string(String)
    case number(Double)
    case boolean(Bool)
    case object([String: TXJSONValue])
    case array([TXJSONValue])
    case null

    public init(from decoder: Decoder) throws {
        let value = try decoder.singleValueContainer()
        if value.decodeNil() {
            self = .null
        } else if let bool = try? value.decode(Bool.self) {
            self = .boolean(bool)
        } else if let number = try? value.decode(Double.self) {
            self = .number(number)
        } else if let string = try? value.decode(String.self) {
            self = .string(string)
        } else if let object = try? value.decode([String: TXJSONValue].self) {
            self = .object(object)
        } else {
            self = .array(try value.decode([TXJSONValue].self))
        }
    }
}

public struct TXRenderSnapshot: Decodable {
    public struct Node: Decodable {
        public let id: String
        public let type: String
        public let text: String
        public let action: String
        public let disabled: Bool
        public let fontSize: CGFloat
        public let fontWeight: Int
        public let maxLines: Int
        public let textAlign: String?
        public let lineHeight: CGFloat?
        public let letterSpacing: CGFloat?
        public let padding: CGFloat
        public let url: String?
        public let description: String?
        public let fit: String?
        public let placeholder: String?
        public let backgroundColor: String?
        public let color: String?
        public let props: [String: TXJSONValue]?
        public let x: CGFloat
        public let y: CGFloat
        public let width: CGFloat
        public let height: CGFloat
    }
    public let revision: UInt64
    public let height: CGFloat
    public let nodes: [Node]
}

@_spi(Testing)
@MainActor
public final class TXSynchronousTemplateEngine {
    public init() {}
    private var runtime = templatex.Runtime()
    private let decoder = JSONDecoder()
    private var appliedTheme = ""

    private func synchronizeTheme() throws {
        let json = TXConfiguration.themeJSON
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

    public func render(width: CGFloat) throws -> TXRenderSnapshot {
        try synchronizeTheme()
        return try decoder.decode(
            TXRenderSnapshot.self,
            from: checked(
                runtime.renderMeasured(
                    Float(width),
                    { _, json, width, mode, _, _, outWidth, outHeight in
                        guard let json, let outWidth, let outHeight,
                            let spec = try? JSONDecoder().decode(TextSpec.self, from: Data(String(cString: json).utf8))
                        else { return }
                        let layout = NativeTextLayout(spec: spec, width: mode == 0 ? 1_000_000 : CGFloat(width))
                        outWidth.pointee = Float(layout.size.width)
                        outHeight.pointee = Float(layout.size.height)
                    })))
    }
}
