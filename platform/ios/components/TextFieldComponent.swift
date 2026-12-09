import UIKit

@MainActor
final class TextFieldComponent: Component {
    var onInput: (([String: Any]) -> Void)?

    override func makeView(imageLoader: TemplateImageLoader, components: TemplateComponentRegistry) throws -> UIView {
        input
    }

    private lazy var input: SingleLineInput = {
        let input = SingleLineInput(frame: .zero)
        input.onInput = { [weak self] payload in self?.onInput?(payload) }
        return input
    }()

    override func updateEvent(interaction: NodeInteraction, requiresEventHandle: Bool) {
        super.updateEvent(interaction: interaction, requiresEventHandle: requiresEventHandle)
        input.isEnabled = !node.typed.textFieldProperties.disabled
        if !input.isEnabled { input.resignFirstResponder() }
    }

    override func updateComponent(components: TemplateComponentRegistry) {
        input.onInput =
            node.typed.textFieldProperties.inputAction.isEmpty
            ? nil : { [weak self] payload in self?.onInput?(payload) }
        input.configure(node.typed.textFieldProperties, border: border.contentInsets(style: node.typed))
    }

    override func release() {
        onInput = nil
        input.onInput = nil
        input.resignFirstResponder()
        super.release()
    }
}

// Corresponds to LynxTextFieldLite: the view owns text geometry and editing state.
@MainActor
final class SingleLineInput: UITextField, UITextFieldDelegate {
    var onInput: (([String: Any]) -> Void)?
    private var contentInsets = UIEdgeInsets.zero
    private var resolved: String?
    private var deferred: String?
    private var emitted: String?
    private var echoes: [String] = []
    private var readOnly = false

    override init(frame: CGRect) {
        super.init(frame: frame)
        delegate = self
        borderStyle = .none
        returnKeyType = .done
        addTarget(self, action: #selector(changed), for: .editingChanged)
    }

    required init?(coder: NSCoder) { fatalError("init(coder:) has not been implemented") }

    override func textRect(forBounds bounds: CGRect) -> CGRect { bounds.inset(by: contentInsets) }
    override func editingRect(forBounds bounds: CGRect) -> CGRect { textRect(forBounds: bounds) }
    override func placeholderRect(forBounds bounds: CGRect) -> CGRect { textRect(forBounds: bounds) }

    func configure(_ p: GeneratedTextFieldProperties, border: UIEdgeInsets) {
        readOnly = p.readOnly
        isEnabled = !p.disabled
        if p.disabled || p.readOnly { resignFirstResponder() }
        let nextInsets = UIEdgeInsets(
            top: p.padding + border.top, left: p.padding + border.left,
            bottom: p.padding + border.bottom, right: p.padding + border.right)
        if contentInsets != nextInsets {
            contentInsets = nextInsets
            setNeedsLayout()
        }
        let nextFont = UIFont.systemFont(ofSize: p.fontSize, weight: .templateX(p.fontWeight))
        let color = UIColor(templateXHex: p.color) ?? .black
        let alignment: NSTextAlignment =
            p.textAlign == .center ? .center : p.textAlign == .right ? .right : .left
        // Avoid rewriting attributed text on value echoes: that would clear marked text/selection.
        if font != nextFont || textColor != color || textAlignment != alignment
            || (defaultTextAttributes[.kern] as? CGFloat ?? 0) != p.letterSpacing
        {
            defaultTextAttributes = [.font: nextFont, .foregroundColor: color, .kern: p.letterSpacing]
            font = nextFont
            textColor = color
            textAlignment = alignment
        }
        if placeholder != p.placeholder {
            placeholder = p.placeholder
        }
        guard resolved != p.value else { return }
        resolved = p.value
        if let echo = echoes.firstIndex(of: p.value) {
            echoes.removeFirst(echo + 1)
            if !echoes.isEmpty || markedTextRange != nil { return }
        } else {
            echoes.removeAll()
        }
        if markedTextRange != nil { deferred = p.value } else { apply(p.value) }
    }

    private func apply(_ value: String) {
        if text != value {
            let range = selectedTextRange
            let start = range.map { offset(from: beginningOfDocument, to: $0.start) }
            let end = range.map { offset(from: beginningOfDocument, to: $0.end) }
            text = value
            let length = (value as NSString).length
            if let start, let end,
                let from = position(from: beginningOfDocument, offset: min(start, length)),
                let to = position(from: beginningOfDocument, offset: min(end, length))
            {
                selectedTextRange = textRange(from: from, to: to)
            }
        }
        emitted = text ?? ""
    }

    @objc private func changed() {
        guard isEnabled, !readOnly, markedTextRange == nil else { return }
        if let deferred {
            self.deferred = nil
            apply(deferred)
            return
        }
        let value = text ?? ""
        guard value != emitted else { return }
        emitted = value
        guard let onInput else { return }
        echoes.append(value)
        if echoes.count > 64 { echoes.removeFirst() }
        let range = selectedTextRange
        onInput([
            "value": value, "isComposing": false,
            "selectionStart": range.map { offset(from: beginningOfDocument, to: $0.start) } ?? -1,
            "selectionEnd": range.map { offset(from: beginningOfDocument, to: $0.end) } ?? -1,
        ])
    }

    func textField(_ textField: UITextField, shouldChangeCharactersIn range: NSRange, replacementString string: String)
        -> Bool
    {
        !readOnly && string.rangeOfCharacter(from: .newlines) == nil
    }

    func textFieldShouldReturn(_ textField: UITextField) -> Bool {
        resignFirstResponder()
        return true
    }

    override func unmarkText() {
        super.unmarkText()
        changed()
    }
}
