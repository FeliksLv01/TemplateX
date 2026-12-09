import UIKit

struct TextSpec: Equatable {
    let text: String
    let fontSize: CGFloat
    let fontWeight: Int
    let maxLines: Int
    let textAlign: TextAlign
    let lineHeight: CGFloat?
    let letterSpacing: CGFloat?
    let color: String?
}

extension UIColor {
    convenience init?(templateXHex: String) {
        guard templateXHex.count == 7 || templateXHex.count == 9, templateXHex.first == "#",
            let rgb = UInt32(templateXHex.dropFirst(), radix: 16)
        else { return nil }
        let rgba = templateXHex.count == 9 ? rgb : (rgb << 8) | 0xff
        self.init(
            red: CGFloat((rgba >> 24) & 0xff) / 255,
            green: CGFloat((rgba >> 16) & 0xff) / 255,
            blue: CGFloat((rgba >> 8) & 0xff) / 255, alpha: CGFloat(rgba & 0xff) / 255)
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
        paragraph.alignment = spec.textAlign == .center ? .center : spec.textAlign == .right ? .right : .left
        if let lineHeight = spec.lineHeight, lineHeight > 0 {
            paragraph.minimumLineHeight = lineHeight
            paragraph.maximumLineHeight = lineHeight
        }
        storage = NSTextStorage(
            string: spec.text,
            attributes: [
                .font: UIFont.systemFont(ofSize: spec.fontSize, weight: .templateX(spec.fontWeight)),
                .paragraphStyle: paragraph,
                .kern: spec.letterSpacing ?? 0,
                .foregroundColor: spec.color.flatMap(UIColor.init(templateXHex:)) ?? .black,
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

public final class NativeTextView: UIView {
    private var textLayout: NativeTextLayout?

    private var layoutSpec: TextSpec?
    private var layoutWidth: CGFloat = 0

    func resetForReuse() {
        textLayout = nil
        layoutSpec = nil
        layoutWidth = 0
        textInset = .zero
        layer.contents = nil
        setNeedsDisplay()
    }

    private func updateLayout(spec: TextSpec, width: CGFloat) {
        if layoutWidth == width, layoutSpec == spec { return }
        textLayout = NativeTextLayout(spec: spec, width: width)
        layoutSpec = spec
        layoutWidth = width
    }

    func configure(_ parameters: GeneratedTextProperties, border: UIEdgeInsets) {
        let text = parameters.text
        let padding = parameters.padding
        isAccessibilityElement = true
        accessibilityTraits.insert(.staticText)
        accessibilityLabel = text
        updateLayout(
            spec: TextSpec(
                text: text,
                fontSize: parameters.fontSize,
                fontWeight: parameters.fontWeight,
                maxLines: parameters.maxLines,
                textAlign: parameters.textAlign,
                lineHeight: parameters.lineHeight,
                letterSpacing: parameters.letterSpacing,
                color: parameters.color),
            width: bounds.width - 2 * padding - border.left - border.right)
        textInset = CGPoint(x: padding + border.left, y: padding + border.top)
        setNeedsDisplay()
    }

    public func configure(_ node: TemplateRenderSnapshot.Node, border: UIEdgeInsets = .zero) {
        isAccessibilityElement = true
        accessibilityTraits.insert(.staticText)
        accessibilityLabel = node.text
        backgroundColor = .clear
        clipsToBounds = true
        updateLayout(
            spec: TextSpec(
                text: node.text, fontSize: node.fontSize,
                fontWeight: node.fontWeight, maxLines: node.maxLines,
                textAlign: node.textAlign.flatMap(TextAlign.init(rawValue:)) ?? .left, lineHeight: node.lineHeight,
                letterSpacing: node.letterSpacing, color: node.color),
            width: bounds.width - 2 * node.padding - border.left - border.right)
        textInset = CGPoint(x: node.padding + border.left, y: node.padding + border.top)
        setNeedsDisplay()
    }

    private var textInset = CGPoint.zero
    public override func draw(_ rect: CGRect) {
        guard let context = UIGraphicsGetCurrentContext() else { return }
        context.saveGState()
        context.translateBy(x: textInset.x, y: textInset.y)
        textLayout?.draw()
        context.restoreGState()
    }
}
