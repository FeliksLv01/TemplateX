import CxxStdlib
import Foundation
import TemplateXCore

public struct CardSnapshot: Decodable {
    public struct Node: Decodable {
        public let id: String
        public let type: String
        public let text: String
        public let action: String
        public let disabled: Bool
        public let fontSize: CGFloat
        public let fontWeight: Int
        public let maxLines: Int
        public let padding: CGFloat
        public let x: CGFloat
        public let y: CGFloat
        public let width: CGFloat
        public let height: CGFloat
    }
    public let revision: UInt64
    public let height: CGFloat
    public let nodes: [Node]
}

@MainActor
public final class CardEngine {
    public init() {}
    private var runtime = templatex.Runtime()
    private let decoder = JSONDecoder()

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
        _ = try checked(runtime.load(std.string(json)))
    }

    public func updateData(_ patch: String) throws {
        _ = try checked(runtime.updateData(std.string(patch)))
    }

    public func dispatch(_ handle: String, payload: String = "{}") throws {
        _ = try checked(runtime.dispatch(std.string(handle), std.string(payload)))
    }

    public func render(width: CGFloat) throws -> CardSnapshot {
        try decoder.decode(CardSnapshot.self, from: checked(runtime.renderMeasured(Float(width), { _, json, width, mode, _, _, outWidth, outHeight in
            guard let json, let outWidth, let outHeight,
                  let spec = try? JSONDecoder().decode(TextSpec.self, from: Data(String(cString: json).utf8)) else { return }
            let layout = NativeTextLayout(spec: spec, width: mode == 0 ? 1_000_000 : CGFloat(width))
            outWidth.pointee = Float(layout.size.width)
            outHeight.pointee = Float(layout.size.height)
        })))
    }
}
