import Foundation

public struct TemplateThemeFont: Codable {
    public let fontSize: CGFloat
    public let fontWeight: Int
    public let lineHeight: CGFloat?

    public init(fontSize: CGFloat, fontWeight: Int = 400, lineHeight: CGFloat? = nil) {
        self.fontSize = fontSize
        self.fontWeight = fontWeight
        self.lineHeight = lineHeight
    }
}

public struct TemplateThemeTokens: Codable {
    public let color: [String: String]
    public let font: [String: TemplateThemeFont]

    public init(color: [String: String] = [:], font: [String: TemplateThemeFont] = [:]) {
        self.color = color
        self.font = font
    }
}

@MainActor
public protocol TemplateThemeTokenProvider {
    func snapshot() throws -> TemplateThemeTokens
}

@MainActor
public enum TemplateConfiguration {
    public private(set) static var themeTokenProvider: (any TemplateThemeTokenProvider)?
    static var themeJSON = "{\"color\":{},\"font\":{}}"
    private static var observers: [UUID: (String) -> Void] = [:]

    public static func configure(themeTokenProvider provider: (any TemplateThemeTokenProvider)?) throws {
        let tokens = try provider?.snapshot() ?? TemplateThemeTokens()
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
