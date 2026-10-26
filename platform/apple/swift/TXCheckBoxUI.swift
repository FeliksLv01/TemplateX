import UIKit

@MainActor
final class TXCheckBoxUI: TXPlatformUI {
    var onChange: ((Bool) -> Void)?
    private lazy var checkbox: TXNativeCheckBox = {
        let view = TXNativeCheckBox(frame: .zero)
        view.onChange = { [weak self] checked in self?.onChange?(checked) }
        return view
    }()
    override func makeView(imageLoader: TXImageLoader, components: TXNativeComponentRegistry) throws -> UIView {
        checkbox
    }
    override func updateEvent(interaction: TXNodeInteraction, requiresEventHandle: Bool) {
        checkbox.isEnabled = !node.typed.checkBoxProperties.disabled
    }
    override func updateComponent(components: TXNativeComponentRegistry) {
        checkbox.configure(node.typed.checkBoxProperties, border: border.contentInsets(style: node.typed))
    }
    override func release() {
        onChange = nil
        checkbox.onChange = nil
        super.release()
    }
}

@MainActor
final class TXNativeCheckBox: UIControl {
    var onChange: ((Bool) -> Void)?
    private var parameters: TXGeneratedCheckBoxProperties?
    private var contentInsets = UIEdgeInsets.zero
    private lazy var backgroundLayer: CAShapeLayer = {
        let layer = CAShapeLayer()
        self.layer.addSublayer(layer)
        return layer
    }()
    private lazy var markLayer: CAShapeLayer = {
        let layer = CAShapeLayer()
        self.layer.addSublayer(layer)
        return layer
    }()
    override var isEnabled: Bool {
        didSet {
            updateAccessibility()
            setNeedsLayout()
        }
    }
    override init(frame: CGRect) {
        super.init(frame: frame)
        isOpaque = false
        isAccessibilityElement = true
        addTarget(self, action: #selector(activate), for: .touchUpInside)
    }
    required init?(coder: NSCoder) { fatalError("init(coder:) has not been implemented") }
    func configure(_ p: TXGeneratedCheckBoxProperties, border: UIEdgeInsets) {
        parameters = p
        isEnabled = !p.disabled
        contentInsets = UIEdgeInsets(
            top: p.padding + border.top, left: p.padding + border.left,
            bottom: p.padding + border.bottom, right: p.padding + border.right)
        updateAccessibility()
        setNeedsLayout()
    }
    private func updateAccessibility() {
        guard let p = parameters else { return }
        accessibilityLabel = p.description.isEmpty ? "CheckBox" : p.description
        accessibilityValue = p.indeterminate ? "半选" : p.checked ? "已选中" : "未选中"
        accessibilityTraits = [.button]
        if p.checked || p.indeterminate { accessibilityTraits.insert(.selected) }
        if !isEnabled { accessibilityTraits.insert(.notEnabled) }
    }
    @objc private func activate() {
        guard isEnabled, let p = parameters else { return }
        onChange?(p.indeterminate || !p.checked)
    }
    override func accessibilityActivate() -> Bool {
        guard isEnabled, onChange != nil else { return false }
        activate()
        return true
    }
    override func layoutSubviews() {
        super.layoutSubviews()
        guard let p = parameters else { return }
        let content = bounds.inset(by: contentInsets)
        let side = max(0, min(20, min(content.width, content.height)))
        let rect = CGRect(x: content.midX - side / 2, y: content.midY - side / 2, width: side, height: side)
        let selected = p.checked || p.indeterminate
        let square = p.shape == "square"
        let line = selected ? 0 : side * (square ? 0.08335 : 0.075)
        CATransaction.begin()
        CATransaction.setDisableActions(true)
        backgroundLayer.frame = bounds
        markLayer.frame = bounds
        backgroundLayer.lineWidth = line
        backgroundLayer.path =
            UIBezierPath(
                roundedRect: rect.insetBy(dx: line / 2, dy: line / 2),
                cornerRadius: max(0, side * (square ? 0.177778 : 0.5) - line / 2)
            ).cgPath
        backgroundLayer.fillColor =
            (selected
            ? UIColor(templateXHex: p.checkedColor) ?? UIColor(templateXHex: "#3077F1")!
            : isEnabled ? .clear : UIColor(templateXHex: p.disabledFillColor) ?? UIColor(templateXHex: "#F2F2F2")!)
            .cgColor
        backgroundLayer.strokeColor =
            selected
            ? UIColor.clear.cgColor
            : (UIColor(templateXHex: p.uncheckedBorderColor) ?? UIColor(templateXHex: "#CCCCCC")!).cgColor
        markLayer.fillColor = (UIColor(templateXHex: p.checkmarkColor) ?? .white).cgColor
        if p.indeterminate {
            let mark = CGRect(
                x: rect.minX + side * (square ? 0.2333 : 0.26), y: rect.minY + side * (square ? 0.4556 : 0.46),
                width: side * (square ? 0.5334 : 0.48), height: side * (square ? 0.0888 : 0.08))
            markLayer.path = UIBezierPath(roundedRect: mark, cornerRadius: mark.height / 2).cgPath
        } else {
            markLayer.path =
                p.checked ? (square ? squareCheckmarkPath(in: rect) : circleCheckmarkPath(in: rect)).cgPath : nil
        }
        backgroundLayer.opacity = !isEnabled && selected ? 0.3 : 1
        markLayer.opacity = backgroundLayer.opacity
        CATransaction.commit()
    }
    private func circleCheckmarkPath(in rect: CGRect) -> UIBezierPath {
        let path = UIBezierPath()
        path.move(to: point(x: 0.70976, y: 0.40104, in: rect))
        path.addCurve(
            to: point(x: 0.70892, y: 0.35013, in: rect),
            controlPoint1: point(x: 0.72372, y: 0.38675, in: rect),
            controlPoint2: point(x: 0.72334, y: 0.36396, in: rect)
        )
        path.addCurve(
            to: point(x: 0.65753, y: 0.35097, in: rect),
            controlPoint1: point(x: 0.69450, y: 0.33631, in: rect),
            controlPoint2: point(x: 0.67149, y: 0.33668, in: rect)
        )
        path.addLine(to: point(x: 0.44091, y: 0.57267, in: rect))
        path.addLine(to: point(x: 0.36203, y: 0.49455, in: rect))
        path.addCurve(
            to: point(x: 0.31063, y: 0.49455, in: rect),
            controlPoint1: point(x: 0.34784, y: 0.48049, in: rect),
            controlPoint2: point(x: 0.32482, y: 0.48049, in: rect)
        )
        path.addCurve(
            to: point(x: 0.31063, y: 0.54546, in: rect),
            controlPoint1: point(x: 0.29644, y: 0.50861, in: rect),
            controlPoint2: point(x: 0.29644, y: 0.53140, in: rect)
        )
        path.addLine(to: point(x: 0.41563, y: 0.64946, in: rect))
        path.addCurve(
            to: point(x: 0.44163, y: 0.66000, in: rect),
            controlPoint1: point(x: 0.42252, y: 0.65628, in: rect),
            controlPoint2: point(x: 0.43189, y: 0.66008, in: rect)
        )
        path.addCurve(
            to: point(x: 0.46745, y: 0.64904, in: rect),
            controlPoint1: point(x: 0.45137, y: 0.65992, in: rect),
            controlPoint2: point(x: 0.46068, y: 0.65597, in: rect)
        )
        path.close()
        return path
    }

    private func squareCheckmarkPath(in rect: CGRect) -> UIBezierPath {
        let path = UIBezierPath()
        path.move(to: point(x: 0.73307, y: 0.39004, in: rect))
        path.addCurve(
            to: point(x: 0.73213, y: 0.33348, in: rect),
            controlPoint1: point(x: 0.74858, y: 0.37417, in: rect),
            controlPoint2: point(x: 0.74816, y: 0.34884, in: rect)
        )
        path.addCurve(
            to: point(x: 0.67503, y: 0.33441, in: rect),
            controlPoint1: point(x: 0.71611, y: 0.31812, in: rect),
            controlPoint2: point(x: 0.69054, y: 0.31853, in: rect)
        )
        path.addLine(to: point(x: 0.43434, y: 0.58075, in: rect))
        path.addLine(to: point(x: 0.34671, y: 0.49394, in: rect))
        path.addCurve(
            to: point(x: 0.28959, y: 0.49394, in: rect),
            controlPoint1: point(x: 0.33093, y: 0.47832, in: rect),
            controlPoint2: point(x: 0.30537, y: 0.47832, in: rect)
        )
        path.addCurve(
            to: point(x: 0.28959, y: 0.55051, in: rect),
            controlPoint1: point(x: 0.27382, y: 0.50956, in: rect),
            controlPoint2: point(x: 0.27382, y: 0.53489, in: rect)
        )
        path.addLine(to: point(x: 0.40626, y: 0.66607, in: rect))
        path.addCurve(
            to: point(x: 0.43515, y: 0.67778, in: rect),
            controlPoint1: point(x: 0.41391, y: 0.67365, in: rect),
            controlPoint2: point(x: 0.42432, y: 0.67787, in: rect)
        )
        path.addCurve(
            to: point(x: 0.46384, y: 0.66560, in: rect),
            controlPoint1: point(x: 0.44597, y: 0.67769, in: rect),
            controlPoint2: point(x: 0.45631, y: 0.67331, in: rect)
        )
        path.close()
        return path
    }

    private func point(x: CGFloat, y: CGFloat, in rect: CGRect) -> CGPoint {
        CGPoint(x: rect.minX + rect.width * x, y: rect.minY + rect.height * y)
    }
}
