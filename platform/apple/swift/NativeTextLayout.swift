import UIKit

struct TextSpec: Decodable {
    let text: String
    let fontSize: CGFloat
    let fontWeight: Int
    let maxLines: Int
}

final class NativeTextLayout {
    let storage: NSTextStorage
    let manager = NSLayoutManager()
    let container: NSTextContainer
    let size: CGSize

    init(spec: TextSpec, width: CGFloat) {
        let paragraph = NSMutableParagraphStyle()
        paragraph.lineBreakMode = .byWordWrapping
        storage = NSTextStorage(string: spec.text, attributes: [
            .font: UIFont.systemFont(ofSize: spec.fontSize, weight: spec.fontWeight == 700 ? .bold : .regular),
            .paragraphStyle: paragraph,
            .foregroundColor: UIColor(red: 0x17 / 255, green: 0x3b / 255, blue: 0x36 / 255, alpha: 1)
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
        size = spec.text.isEmpty ? .zero : CGSize(width: ceil(rect.maxX), height: ceil(max(rect.maxY, extra)))
    }

    func draw() {
        let range = manager.glyphRange(for: container)
        manager.drawBackground(forGlyphRange: range, at: .zero)
        manager.drawGlyphs(forGlyphRange: range, at: .zero)
    }
}

public final class NativeTextView: UIView {
    private var textLayout: NativeTextLayout?

    public func configure(_ node: DocumentSnapshot.Node) {
        isAccessibilityElement = true
        accessibilityLabel = node.text
        backgroundColor = .clear
        clipsToBounds = true
        textLayout = NativeTextLayout(spec: TextSpec(text: node.text, fontSize: node.fontSize,
                                                    fontWeight: node.fontWeight, maxLines: node.maxLines),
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
