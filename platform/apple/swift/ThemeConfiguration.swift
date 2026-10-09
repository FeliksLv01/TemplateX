import Foundation

public struct TXThemeFont: Codable {
    public let fontSize: CGFloat
    public let fontWeight: Int
    public let lineHeight: CGFloat?

    public init(fontSize: CGFloat, fontWeight: Int = 400, lineHeight: CGFloat? = nil) {
        self.fontSize = fontSize
        self.fontWeight = fontWeight
        self.lineHeight = lineHeight
    }
}

public struct TXThemeTokens: Codable {
    public let color: [String: String]
    public let font: [String: TXThemeFont]

    public init(color: [String: String] = [:], font: [String: TXThemeFont] = [:]) {
        self.color = color
        self.font = font
    }
}

@MainActor
public protocol TXThemeTokenProvider {
    func snapshot() throws -> TXThemeTokens
}

@MainActor
public enum TXConfiguration {
    public private(set) static var themeTokenProvider: (any TXThemeTokenProvider)?
    static var themeJSON = "{\"color\":{},\"font\":{}}"
    private static var observers: [UUID: (String) -> Void] = [:]

    public static func configure(themeTokenProvider provider: (any TXThemeTokenProvider)?) throws {
        let tokens = try provider?.snapshot() ?? TXThemeTokens()
        guard tokens.color.count <= 256, tokens.font.count <= 256,
            tokens.color.allSatisfy({
                !$0.key.isEmpty && $0.key.count <= 64
                    && $0.value.range(of: "^#[0-9a-fA-F]{6}([0-9a-fA-F]{2})?$", options: .regularExpression) != nil
            }),
            tokens.font.allSatisfy({
                !$0.key.isEmpty && $0.key.count <= 64 && $0.value.fontSize.isFinite
                    && (1...256).contains($0.value.fontSize) && (100...900).contains($0.value.fontWeight)
                    && $0.value.fontWeight % 100 == 0
                    && ($0.value.lineHeight.map { $0.isFinite && (0...512).contains($0) } ?? true)
            })
        else { throw ThemeError.invalidSnapshot }
        let json = String(decoding: try JSONEncoder().encode(tokens), as: UTF8.self)
        themeTokenProvider = provider
        themeJSON = json
        for observer in Array(observers.values) { observer(json) }
    }

    public static func refreshTheme() throws { try configure(themeTokenProvider: themeTokenProvider) }

    static func observe(_ observer: @escaping (String) -> Void) -> UUID {
        let id = UUID()
        observers[id] = observer
        return id
    }

    static func removeObserver(_ id: UUID?) {
        if let id { observers.removeValue(forKey: id) }
    }

    private enum ThemeError: Error { case invalidSnapshot }
}
