import UIKit

@MainActor
final class TXShadowPainter {
    private var layers: [CALayer] = []

    func remove() {
        for layer in layers {
            layer.removeFromSuperlayer()
        }
        layers.removeAll()
    }

    func update(
        view: UIView, style: TXGeneratedNodeProperties, border: TXBorderPainter,
        defaultRadius: CGFloat
    ) {
        remove()
        guard !view.isHidden, view.superview != nil, let items = style.boxShadow, !items.isEmpty,
            view.bounds.width > 0, view.bounds.height > 0
        else { return }
        for item in items.reversed() {
            guard let color = UIColor(templateXHex: item.color) else { continue }
            let x = item.x
            let y = item.y
            let blur = item.blur
            let spread = item.spread
            let shadow = CALayer()
            shadow.frame = view.frame
            shadow.shadowColor = color.cgColor
            shadow.shadowOpacity = 1
            shadow.shadowRadius = CGFloat(blur) * 0.5
            shadow.shadowOffset = CGSize(width: x, height: y)
            let inset = max(CGFloat(spread), -min(view.bounds.width, view.bounds.height) * 0.5)
            let isInset = item.inset
            let shadowBounds = view.bounds.insetBy(
                dx: isInset ? inset : -inset,
                dy: isInset ? inset : -inset)
            let outline = border.outlinePath(
                style: style, bounds: view.bounds,
                defaultRadius: defaultRadius)
            let path = border.shadowPath(
                style: style, bounds: shadowBounds,
                spread: isInset ? inset : -inset,
                defaultRadius: defaultRadius)
            if isInset {
                let inverse = CGMutablePath()
                let outer = view.bounds.insetBy(
                    dx: -300 - abs(CGFloat(x)),
                    dy: -300 - abs(CGFloat(y)))
                inverse.move(to: CGPoint(x: outer.minX, y: outer.minY))
                inverse.addLine(to: CGPoint(x: outer.minX, y: outer.maxY))
                inverse.addLine(to: CGPoint(x: outer.maxX, y: outer.maxY))
                inverse.addLine(to: CGPoint(x: outer.maxX, y: outer.minY))
                inverse.closeSubpath()
                inverse.addPath(path)
                shadow.shadowPath = inverse
                let mask = CAShapeLayer()
                mask.path = outline
                shadow.mask = mask
                view.layer.insertSublayer(shadow, at: 0)
            } else {
                shadow.opacity = view.layer.opacity
                shadow.shadowPath = path
                let mask = CAShapeLayer()
                let ring = CGMutablePath()
                ring.addRect(
                    view.bounds.insetBy(
                        dx: -3 * (CGFloat(blur) + max(inset, 0)) - 5,
                        dy: -3 * (CGFloat(blur) + max(inset, 0)) - 5))
                ring.addPath(outline)
                mask.path = ring
                mask.fillRule = .evenOdd
                shadow.mask = mask
                view.layer.superlayer?.insertSublayer(shadow, below: view.layer)
            }
            layers.append(shadow)
        }
    }
}
