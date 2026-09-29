import UIKit

struct TextSpec: Decodable {
    let text: String
    let fontSize: CGFloat
    let fontWeight: Int
    let maxLines: Int
    let textAlign: String?
    let lineHeight: CGFloat?
    let letterSpacing: CGFloat?
    let color: String?
}

extension UIColor {
    convenience init?(templateXHex: String) {
        guard templateXHex.count == 7, templateXHex.first == "#",
              let rgb = UInt32(templateXHex.dropFirst(), radix: 16) else { return nil }
        self.init(red: CGFloat((rgb >> 16) & 0xff) / 255,
                  green: CGFloat((rgb >> 8) & 0xff) / 255,
                  blue: CGFloat(rgb & 0xff) / 255, alpha: 1)
    }
}

extension UIFont.Weight {
    static func templateX(_ weight: Int) -> UIFont.Weight {
        switch weight {
        case ...100: return .ultraLight
        case 200: return .thin
        case 300: return .light
        case 400: return .regular
        case 500: return .medium
        case 600: return .semibold
        case 700: return .bold
        case 800: return .heavy
        default: return .black
        }
    }
}

final class NativeTextLayout {
    let storage: NSTextStorage
    let manager = NSLayoutManager()
    let container: NSTextContainer
    let size: CGSize

    init(spec: TextSpec, width: CGFloat) {
        let paragraph = NSMutableParagraphStyle()
        paragraph.lineBreakMode = .byWordWrapping
        paragraph.alignment = spec.textAlign == "center" ? .center : spec.textAlign == "right" ? .right : .left
        if let lineHeight = spec.lineHeight, lineHeight > 0 {
            paragraph.minimumLineHeight = lineHeight
            paragraph.maximumLineHeight = lineHeight
        }
        storage = NSTextStorage(string: spec.text, attributes: [
            .font: UIFont.systemFont(ofSize: spec.fontSize, weight: .templateX(spec.fontWeight)),
            .paragraphStyle: paragraph,
            .kern: spec.letterSpacing ?? 0,
            .foregroundColor: spec.color.flatMap(UIColor.init(templateXHex:)) ??
                UIColor(red: 0x17 / 255, green: 0x3b / 255, blue: 0x36 / 255, alpha: 1)
        ])
        container = NSTextContainer(size: CGSize(width: max(0, width), height: .greatestFiniteMagnitude))
        container.lineFragmentPadding = 0
        container.maximumNumberOfLines = spec.maxLines
        container.lineBreakMode = spec.maxLines > 0 ? .byTruncatingTail : .byWordWrapping
        storage.addLayoutManager(manager)
        manager.addTextContainer(container)
        manager.ensureLayout(for: container)
        let rect = manager.usedRect(for: container)
        // Preserve a trailing newline's empty line when not limited by maxLines.
        let extra = spec.maxLines == 0 ? manager.extraLineFragmentUsedRect.maxY : 0
        size = spec.text.isEmpty ? .zero : CGSize(width: ceil(rect.width), height: ceil(max(rect.maxY, extra)))
    }

    func draw() {
        let range = manager.glyphRange(for: container)
        manager.drawBackground(forGlyphRange: range, at: .zero)
        manager.drawGlyphs(forGlyphRange: range, at: .zero)
    }
}

public final class TXNativeTextView: UIView {
    private var textLayout: NativeTextLayout?

    public func configure(_ node: TXDocumentSnapshot.Node) {
        isAccessibilityElement = true
        accessibilityLabel = node.text
        backgroundColor = .clear
        clipsToBounds = true
        textLayout = NativeTextLayout(spec: TextSpec(text: node.text, fontSize: node.fontSize,
                                                    fontWeight: node.fontWeight, maxLines: node.maxLines,
                                                    textAlign: node.textAlign, lineHeight: node.lineHeight,
                                                    letterSpacing: node.letterSpacing, color: node.color),
                                      width: bounds.width - 2 * node.padding)
        textPadding = node.padding
        setNeedsDisplay()
    }

    private var textPadding: CGFloat = 0
    public override func draw(_ rect: CGRect) {
        guard let context = UIGraphicsGetCurrentContext() else { return }
        context.saveGState()
        context.translateBy(x: textPadding, y: textPadding)
        textLayout?.draw()
        context.restoreGState()
    }
}
