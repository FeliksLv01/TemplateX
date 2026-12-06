import UIKit

#if canImport(RichTextView)
    @_implementationOnly import RichTextView
#endif

struct TXRichSpan: Decodable, Hashable {
    let type: String
    let text: String?
    let url: String?
    let color: String?
    let fontSize: CGFloat?
    let fontWeight: Int?
    let italic: Bool?
    let underline: Bool?
    let strikethrough: Bool?
    let backgroundColor: String?
    let borderRadius: CGFloat?
    let action: String?
    let width: CGFloat?
    let height: CGFloat?
    let align: String?
    let marginLeft: CGFloat?
    let marginRight: CGFloat?
}

func txParseRichSpans(_ input: TXPropertyInput) -> [TXRichSpan]? {
    guard case .array(let items)? = input.json else { return nil }
    return items.compactMap { item in
        guard case .object(let fields) = item else { return nil }
        func field(_ name: String) -> TXPropertyInput { .owned(fields[name]) }
        func length(_ name: String) -> CGFloat? { field(name).number.map { CGFloat($0) } }
        guard let type = field("type").text else { return nil }
        return TXRichSpan(
            type: type, text: field("text").text, url: field("url").text, color: field("color").text,
            fontSize: length("fontSize"), fontWeight: field("fontWeight").number.map(Int.init),
            italic: field("italic").boolean, underline: field("underline").boolean,
            strikethrough: field("strikethrough").boolean, backgroundColor: field("backgroundColor").text,
            borderRadius: length("borderRadius"), action: field("action").text, width: length("width"),
            height: length("height"), align: field("align").text, marginLeft: length("marginLeft"),
            marginRight: length("marginRight"))
    }
}

struct TXRichContent: Hashable {
    let spans: [TXRichSpan]
    let size: CGFloat
    let weight: Int
    let color: String
    let align: String
    let lineHeight: CGFloat
    let spacing: CGFloat
    let maxLines: Int

    func text(_ span: TXRichSpan) -> NSMutableAttributedString {
        var font = UIFont.systemFont(ofSize: span.fontSize ?? size, weight: .templateX(span.fontWeight ?? weight))
        if span.italic == true,
            let descriptor = font.fontDescriptor.withSymbolicTraits(
                font.fontDescriptor.symbolicTraits.union(.traitItalic))
        {
            font = UIFont(descriptor: descriptor, size: font.pointSize)
        }
        let style = NSMutableParagraphStyle()
        style.alignment = align == "center" ? .center : align == "right" ? .right : .left
        style.minimumLineHeight = lineHeight
        var attrs: [NSAttributedString.Key: Any] = [
            .font: font, .kern: spacing, .paragraphStyle: style,
            .foregroundColor: UIColor(templateXHex: span.color ?? color) ?? .black,
        ]
        attrs[.backgroundColor] = span.backgroundColor.flatMap(UIColor.init(templateXHex:))
        if span.underline == true { attrs[.underlineStyle] = NSUnderlineStyle.single.rawValue }
        if span.strikethrough == true { attrs[.strikethroughStyle] = NSUnderlineStyle.single.rawValue }
        return NSMutableAttributedString(string: span.text ?? "", attributes: attrs)
    }

    func measure(width: CGFloat) -> CGSize {
        guard !spans.isEmpty, width > 0 else { return .zero }
        #if canImport(RichTextView)
            let (_, layout) = richLayout(width: width)
            let height =
                maxLines > 0 && layout.lines.count > maxLines
                ? layout.lines[maxLines - 1].frame.maxY : layout.contentSize.height
            let right = layout.runBoxes.map { $0.frame.maxX }.max() ?? 0
            return CGSize(width: ceil(min(width, right)), height: ceil(height))
        #else
            return fallback(width: width, images: [:]).size
        #endif
    }
}

#if canImport(RichTextView)
    private final class TXInlineImage: UIButton {
        var url: String?
        var request: TXImageLoadTask?
        var onTap: (() -> Void)?
        override init(frame: CGRect) {
            super.init(frame: frame)
            imageView?.contentMode = .scaleAspectFit
            addTarget(self, action: #selector(activate), for: .touchUpInside)
        }
        required init?(coder: NSCoder) { nil }
        @objc private func activate() { onTap?() }
        func clear() {
            url = nil
            request?.cancel()
            request = nil
            onTap = nil
            setImage(nil, for: .normal)
        }
    }

    private final class TXInlineImageProvider: RichAttachmentViewProvider {
        let span: TXRichSpan
        let loader: TXImageLoader?
        let onAction: (@MainActor (String) -> Void)?
        init(span: TXRichSpan, loader: TXImageLoader?, onAction: (@MainActor (String) -> Void)?) {
            self.span = span
            self.loader = loader
            self.onAction = onAction
        }
        @MainActor func makeView() -> UIView { TXInlineImage(frame: .zero) }
        @MainActor func updateView(_ view: UIView) {
            guard let image = view as? TXInlineImage else { return }
            if let url = span.url, image.url != url {
                image.clear()
                image.url = url
                image.request = loader?.load(url) { [weak image] bitmap in
                    guard let image, image.url == url else { return }
                    image.setImage(bitmap?.withRenderingMode(.alwaysOriginal), for: .normal)
                }
            }
            image.isUserInteractionEnabled = span.action != nil
            image.onTap = span.action.map { action in { [onAction] in onAction?(action) } }
        }
        @MainActor func prepareForReuse(_ view: UIView) { (view as? TXInlineImage)?.clear() }
    }

    private final class TXRichResolver: RichContentPresentationResolving {
        let inputs: TXRichContent
        let loader: TXImageLoader?
        let onAction: (@MainActor (String) -> Void)?
        init(_ content: TXRichContent, loader: TXImageLoader?, onAction: (@MainActor (String) -> Void)?) {
            inputs = content
            self.loader = loader
            self.onAction = onAction
        }
        func overrideElement(for node: RichContentNode, context: RichContentRenderContext) -> RichElement? {
            guard let index = Int(node.id), inputs.spans.indices.contains(index) else { return nil }
            let span = inputs.spans[index]
            if let image = node.content(as: RichImageContent.self) {
                let font = UIFont.systemFont(ofSize: inputs.size)
                let insets = UIEdgeInsets(top: 0, left: span.marginLeft ?? 0, bottom: 0, right: span.marginRight ?? 0)
                let alignment: RichVerticalAlignment
                switch span.align {
                case "center": alignment = .center
                case "top": alignment = .top
                case "bottom": alignment = .bottom
                default: alignment = .baseline
                }
                return RichAttachmentElement(
                    id: node.id, metrics: .init(size: image.size, padding: insets, verticalAlignment: alignment),
                    font: font, reuseIdentifier: "templatex.inlineImage",
                    provider: TXInlineImageProvider(span: span, loader: loader, onAction: onAction),
                    display: .inline)
            }
            let text = inputs.text(span)
            if let action = node.action {
                text.addAttribute(.richAction, value: action, range: NSRange(location: 0, length: text.length))
            }
            if let radius = span.borderRadius, radius > 0, span.backgroundColor != nil {
                return RichTextBadgeElement(
                    id: node.id, attributedText: text, contentInsets: .zero, cornerRadius: radius, action: node.action)
            }
            return RichTextElement(
                id: node.id, attributedText: text, maximumNumberOfLines: inputs.maxLines,
                lineBreakMode: inputs.maxLines > 0 ? .byTruncatingTail : .byWordWrapping)
        }
    }
    extension TXRichContent {
        fileprivate func richLayout(
            width: CGFloat, loader: TXImageLoader? = nil, onAction: (@MainActor (String) -> Void)? = nil
        ) -> (RichElementSnapshot, RichTextLayout) {
            let nodes: [RichContentNode] = spans.enumerated().compactMap { index, span in
                let action = span.action.map { RichAction(.custom($0)) }
                if span.type == "image" {
                    guard let w = span.width, let h = span.height, w > 0, h > 0 else { return nil }
                    return RichContentNode(
                        id: String(index), type: .image,
                        content: RichImageContent(source: span.url ?? "", size: CGSize(width: w, height: h)),
                        action: action)
                }
                let style = RichTextStyle(
                    bold: (span.fontWeight ?? weight) >= 600, italic: span.italic ?? false,
                    underline: span.underline ?? false,
                    strikethrough: span.strikethrough ?? false, fontScale: (span.fontSize ?? size) / size,
                    foregroundColor: span.color ?? color, backgroundColor: span.backgroundColor)
                return RichContentNode(
                    id: String(index), type: .text, content: RichTextContent(text: span.text ?? "", style: style),
                    action: action)
            }
            let doc = RichContentDocument(id: "richText", children: [.paragraph(id: "paragraph", children: nodes)])
            let snapshot = RichContentRenderer().render(
                document: doc, constrainedWidth: width, configuration: .standard,
                resolver: TXRichResolver(self, loader: loader, onAction: onAction)
            ).snapshot
            let layout = RichTextLayoutEngine.shared.layout(
                snapshot: snapshot, constrainedTo: CGSize(width: width, height: CGFloat.greatestFiniteMagnitude))
            return (snapshot, layout)
        }
    }
#else
    private final class TXRichFallbackLayout {
        let container: NSTextContainer
        let manager = NSLayoutManager()
        let storage: NSTextStorage
        let size: CGSize
        init(_ content: NSAttributedString, width: CGFloat, maxLines: Int) {
            storage = NSTextStorage(attributedString: content)
            container = NSTextContainer(size: CGSize(width: width, height: CGFloat.greatestFiniteMagnitude))
            container.lineFragmentPadding = 0
            container.maximumNumberOfLines = maxLines
            storage.addLayoutManager(manager)
            manager.addTextContainer(container)
            manager.ensureLayout(for: container)
            let bounds = manager.usedRect(for: container)
            size = CGSize(width: ceil(bounds.width), height: ceil(bounds.height))
        }
    }
    extension TXRichContent {
        fileprivate func fallback(width: CGFloat, images: [String: UIImage]) -> TXRichFallbackLayout {
            let string = NSMutableAttributedString(string: "")
            for span in spans {
                let run: NSMutableAttributedString
                if let url = span.url {
                    let attachment = NSTextAttachment()
                    let bitmap = images[url]
                    let font = UIFont.systemFont(ofSize: size)
                    let h = span.height ?? 0
                    let y =
                        span.align == "center"
                        ? (font.capHeight - h) / 2
                        : span.align == "top" ? font.ascender - h : span.align == "bottom" ? font.descender : 0
                    let left = span.marginLeft ?? 0
                    let size = CGSize(width: left + (span.width ?? 0) + (span.marginRight ?? 0), height: h)
                    attachment.bounds = CGRect(origin: CGPoint(x: 0, y: y), size: size)
                    attachment.image = UIImage()
                    run = NSMutableAttributedString(attributedString: NSAttributedString(attachment: attachment))
                    if let bitmap {
                        run.addAttributes(
                            [
                                .init("TemplateXBitmap"): bitmap, .init("TemplateXImageLeft"): left,
                                .init("TemplateXImageWidth"): span.width ?? 0,
                            ], range: NSRange(location: 0, length: run.length))
                    }
                } else {
                    run = text(span)
                    if let radius = span.borderRadius, radius > 0, let background = span.backgroundColor,
                        let color = UIColor(templateXHex: background)
                    {
                        let range = NSRange(location: 0, length: run.length)
                        run.removeAttribute(.backgroundColor, range: range)
                        run.addAttributes(
                            [.init("TemplateXRadius"): radius, .init("TemplateXFill"): color], range: range)
                    }
                }
                if let action = span.action {
                    run.addAttribute(
                        .init("TemplateXAction"), value: action, range: NSRange(location: 0, length: run.length))
                }
                string.append(run)
            }
            return TXRichFallbackLayout(string, width: width, maxLines: maxLines)
        }
    }
#endif

final class TXNativeRichTextView: UIView {
    private let loader: TXImageLoader
    private var content: TXRichContent?
    private var inset = UIEdgeInsets.zero
    private var appliedWidth: CGFloat?
    var onSpan: ((String) -> Void)?
    #if canImport(RichTextView)
        private var visibleHeight = CGFloat.greatestFiniteMagnitude
        private lazy var richView: RichTextView = {
            let view = RichTextView()
            view.actionHandler = { [weak self] _, action in self?.onSpan?(action) }
            return view
        }()
    #else
        private var layout: TXRichFallbackLayout?
        private var images: [String: UIImage] = [:]
        private var tasks: [TXImageLoadTask] = []
    #endif

    init(loader: TXImageLoader) {
        self.loader = loader
        super.init(frame: .zero)
        isOpaque = false
        clipsToBounds = true
        #if canImport(RichTextView)
            addSubview(richView)
        #else
            addGestureRecognizer(UITapGestureRecognizer(target: self, action: #selector(tap(_:))))
        #endif
    }
    required init?(coder: NSCoder) { nil }
    func configure(_ p: TXGeneratedRichTextProperties, border: UIEdgeInsets) {
        inset = UIEdgeInsets(
            top: p.padding + border.top, left: p.padding + border.left, bottom: p.padding + border.bottom,
            right: p.padding + border.right)
        let next = TXRichContent(
            spans: p.spans ?? [], size: p.fontSize, weight: p.fontWeight, color: p.color, align: p.textAlign,
            lineHeight: p.lineHeight, spacing: p.letterSpacing, maxLines: p.maxLines)
        if next != content {
            appliedWidth = nil
            content = next
            #if !canImport(RichTextView)
                for task in tasks { task.cancel() }
                tasks.removeAll()
                images.removeAll()
                for url in Set(next.spans.compactMap(\.url)) {
                    if let task = loader.load(
                        url,
                        completion: { [weak self] image in
                            guard let self, self.content == next else { return }
                            self.images[url] = image
                            self.appliedWidth = nil
                            self.setNeedsLayout()
                        })
                    {
                        tasks.append(task)
                    }
                }
            #endif
        }
        setNeedsLayout()
    }
    override func layoutSubviews() {
        super.layoutSubviews()
        let frame = bounds.inset(by: inset)
        #if canImport(RichTextView)
            richView.frame = CGRect(
                origin: frame.origin, size: CGSize(width: frame.width, height: min(frame.height, visibleHeight)))
        #endif
        guard frame.width > 0, appliedWidth != frame.width, let content else { return }
        appliedWidth = frame.width
        #if canImport(RichTextView)
            let (snapshot, layout) = content.richLayout(width: frame.width, loader: loader) { [weak self] in
                self?.onSpan?($0)
            }
            richView.apply(snapshot, layout: layout)
            visibleHeight =
                content.maxLines > 0 && layout.lines.count >= content.maxLines
                ? layout.lines[content.maxLines - 1].frame.maxY : .greatestFiniteMagnitude
            richView.frame.size.height = min(frame.height, visibleHeight)
            richView.clipsToBounds = true
        #else
            layout = content.fallback(width: frame.width, images: images)
            setNeedsDisplay()
        #endif
    }
    #if !canImport(RichTextView)
        override func draw(_ rect: CGRect) {
            guard let layout else { return }
            let range = layout.manager.glyphRange(for: layout.container)
            let point = CGPoint(x: inset.left, y: inset.top)
            let visible = layout.manager.characterRange(forGlyphRange: range, actualGlyphRange: nil)
            layout.storage.enumerateAttributes(in: visible) { attributes, characters, _ in
                guard let radius = attributes[.init("TemplateXRadius")] as? CGFloat,
                    let fill = attributes[.init("TemplateXFill")] as? UIColor
                else { return }
                let glyphs = layout.manager.glyphRange(forCharacterRange: characters, actualCharacterRange: nil)
                fill.setFill()
                layout.manager.enumerateLineFragments(forGlyphRange: glyphs) { _, _, _, line, _ in
                    let rect = layout.manager.boundingRect(
                        forGlyphRange: NSIntersectionRange(glyphs, line), in: layout.container)
                    UIBezierPath(roundedRect: rect.offsetBy(dx: point.x, dy: point.y), cornerRadius: radius).fill()
                }
            }
            layout.manager.drawBackground(forGlyphRange: range, at: point)
            layout.manager.drawGlyphs(forGlyphRange: range, at: point)
            layout.storage.enumerateAttributes(in: visible) { attributes, characters, _ in
                guard let bitmap = attributes[.init("TemplateXBitmap")] as? UIImage,
                    let attachment = attributes[.attachment] as? NSTextAttachment,
                    let width = attributes[.init("TemplateXImageWidth")] as? CGFloat,
                    let left = attributes[.init("TemplateXImageLeft")] as? CGFloat
                else { return }
                let glyph = layout.manager.glyphIndexForCharacter(at: characters.location)
                let line = layout.manager.lineFragmentRect(forGlyphAt: glyph, effectiveRange: nil)
                let baseline = layout.manager.location(forGlyphAt: glyph)
                bitmap.draw(
                    in: CGRect(
                        x: point.x + line.minX + baseline.x + left,
                        y: point.y + line.minY + baseline.y - attachment.bounds.maxY,
                        width: width, height: attachment.bounds.height))
            }
        }
        @objc private func tap(_ gesture: UITapGestureRecognizer) {
            guard let layout else { return }
            var point = gesture.location(in: self)
            point.x -= inset.left
            point.y -= inset.top
            let index = layout.manager.glyphIndex(for: point, in: layout.container)
            guard index < layout.manager.numberOfGlyphs,
                layout.manager.boundingRect(forGlyphRange: NSRange(location: index, length: 1), in: layout.container)
                    .contains(point)
            else { return }
            let char = layout.manager.characterIndexForGlyph(at: index)
            if let action = layout.storage.attribute(.init("TemplateXAction"), at: char, effectiveRange: nil) as? String
            {
                onSpan?(action)
            }
        }
    #endif
    func reset() {
        onSpan = nil
        content = nil
        appliedWidth = nil
        #if canImport(RichTextView)
            richView.prepareForReuse()
        #else
            for task in tasks { task.cancel() }
            tasks.removeAll()
            images.removeAll()
            layout = nil
        #endif
    }
}

@MainActor
final class TXRichTextUI: TXPlatformUI {
    override func makeView(imageLoader: TXImageLoader, components: TXNativeComponentRegistry) throws -> UIView {
        TXNativeRichTextView(loader: imageLoader)
    }
    override func updateComponent(components: TXNativeComponentRegistry) {
        (view as? TXNativeRichTextView)?.configure(
            node.typed.richTextProperties, border: border.contentInsets(style: node.typed))
    }
    override func release() {
        (view as? TXNativeRichTextView)?.reset()
        super.release()
    }
}
