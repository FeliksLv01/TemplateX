import Foundation
import TemplateX

@MainActor
final class ExampleThemeTokenProvider: TemplateThemeTokenProvider {
    static let shared = ExampleThemeTokenProvider()
    var isDark = false
    var scale: CGFloat = 1

    func snapshot() throws -> TemplateThemeTokens {
        guard let url = Bundle.main.url(forResource: "example-theme", withExtension: "json") else {
            throw CocoaError(.fileNoSuchFile)
        }
        let themes = try JSONDecoder().decode([String: TemplateThemeTokens].self, from: Data(contentsOf: url))
        guard let base = themes[isDark ? "dark" : "light"] else { throw CocoaError(.coderReadCorrupt) }
        return TemplateThemeTokens(
            color: base.color,
            font: base.font.mapValues {
                TemplateThemeFont(
                    fontSize: $0.fontSize * scale, fontWeight: $0.fontWeight,
                    lineHeight: $0.lineHeight.map { $0 * scale })
            })
    }
}
