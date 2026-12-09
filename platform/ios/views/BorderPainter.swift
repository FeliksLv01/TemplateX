import UIKit

enum BorderStyle: String {
    case solid, dashed, dotted, double, groove, ridge, inset, outset, hidden, none, unknown
}

@MainActor
final class BorderPainter {
    private var borderLayer: CALayer?
    private var clipLayer: CAShapeLayer?

    func remove() {
        borderLayer?.removeFromSuperlayer()
        borderLayer = nil
        clipLayer = nil
    }

    private func radii(_ style: GeneratedNodeProperties, fallback: CGFloat, size: CGSize) -> [CGFloat] {
        let length = RadiusLength(value: fallback, percent: false)
        let defaultCorner = CornerRadius(horizontal: length, vertical: length)
        let base = style.borderRadius ?? Array(repeating: defaultCorner, count: 4)
        let overrides = [
            style.borderTopLeftRadius, style.borderTopRightRadius,
            style.borderBottomRightRadius, style.borderBottomLeftRadius,
        ]
        var result = [CGFloat]()
        for i in 0..<4 {
            let corner = overrides[i] ?? base[i]
            result += [corner.horizontal.resolve(size.width), corner.vertical.resolve(size.height)]
        }
        return result
    }

    private func scaledRadii(_ radii: [CGFloat], size: CGSize) -> [CGFloat] {
        var factor: CGFloat = 1
        for (sum, limit) in [
            (radii[0] + radii[2], size.width), (radii[6] + radii[4], size.width),
            (radii[1] + radii[7], size.height), (radii[3] + radii[5], size.height),
        ] where sum > 0 {
            factor = min(factor, limit / sum)
        }
        return radii.map { max(0, $0 * factor) }
    }

    func outlinePath(style: GeneratedNodeProperties, bounds: CGRect, defaultRadius: CGFloat) -> CGPath {
        path(bounds, scaledRadii(radii(style, fallback: defaultRadius, size: bounds.size), size: bounds.size)).cgPath
    }

    func shadowPath(
        style: GeneratedNodeProperties, bounds: CGRect, spread: CGFloat,
        defaultRadius: CGFloat
    ) -> CGPath {
        let original = CGRect(
            origin: .zero,
            size: CGSize(
                width: bounds.width - 2 * spread,
                height: bounds.height - 2 * spread))
        let corners = scaledRadii(
            radii(style, fallback: defaultRadius, size: original.size),
            size: original.size
        ).map { max(0, $0 - spread) }
        return path(bounds, scaledRadii(corners, size: bounds.size)).cgPath
    }

    func contentPath(style: GeneratedNodeProperties, bounds: CGRect, widths: UIEdgeInsets) -> CGPath {
        let radius = scaledRadii(radii(style, fallback: 0, size: bounds.size), size: bounds.size)
        return insetPath(bounds, radius, [widths.top, widths.right, widths.bottom, widths.left], 1).cgPath
    }

    private func path(_ bounds: CGRect, _ radius: [CGFloat]) -> UIBezierPath {
        let x = bounds.minX
        let y = bounds.minY
        let w = bounds.width
        let h = bounds.height
        let p = CGMutablePath()
        p.move(to: CGPoint(x: x, y: y + radius[1]))
        func arc(_ center: CGPoint, _ rx: CGFloat, _ ry: CGFloat, _ start: CGFloat, _ end: CGFloat) {
            guard rx > 0, ry > 0 else {
                p.addLine(to: CGPoint(x: center.x + rx * cos(start), y: center.y + ry * sin(start)))
                p.addLine(to: CGPoint(x: center.x + rx * cos(end), y: center.y + ry * sin(end)))
                return
            }
            let transform = CGAffineTransform(translationX: center.x, y: center.y).scaledBy(x: 1, y: ry / rx)
            p.addArc(
                center: .zero, radius: rx, startAngle: start, endAngle: end,
                clockwise: false, transform: transform)
        }
        arc(CGPoint(x: x + radius[0], y: y + radius[1]), radius[0], radius[1], .pi, 3 * .pi / 2)
        arc(CGPoint(x: x + w - radius[2], y: y + radius[3]), radius[2], radius[3], 3 * .pi / 2, 0)
        arc(CGPoint(x: x + w - radius[4], y: y + h - radius[5]), radius[4], radius[5], 0, .pi / 2)
        arc(CGPoint(x: x + radius[6], y: y + h - radius[7]), radius[6], radius[7], .pi / 2, .pi)
        p.closeSubpath()
        return UIBezierPath(cgPath: p)
    }

    private func adjustedWidths(_ bounds: CGRect, _ widths: [CGFloat]) -> [CGFloat] {
        var result = widths
        let horizontal = result[1] + result[3]
        if horizontal > bounds.width && horizontal > 0 {
            let scale = bounds.width / horizontal
            result[1] *= scale
            result[3] *= scale
        }
        let vertical = result[0] + result[2]
        if vertical > bounds.height && vertical > 0 {
            let scale = bounds.height / vertical
            result[0] *= scale
            result[2] *= scale
        }
        return result
    }

    private func insetPath(_ bounds: CGRect, _ radii: [CGFloat], _ widths: [CGFloat], _ fraction: CGFloat)
        -> UIBezierPath
    {
        let adjusted = adjustedWidths(bounds, widths)
        let top = adjusted[0] * fraction
        let right = adjusted[1] * fraction
        let bottom = adjusted[2] * fraction
        let left = adjusted[3] * fraction
        let inner = bounds.inset(by: UIEdgeInsets(top: top, left: left, bottom: bottom, right: right))
        let reduced = [
            max(0, radii[0] - left), max(0, radii[1] - top),
            max(0, radii[2] - right), max(0, radii[3] - top),
            max(0, radii[4] - right), max(0, radii[5] - bottom),
            max(0, radii[6] - left), max(0, radii[7] - bottom),
        ]
        return path(inner, scaledRadii(reduced, size: inner.size))
    }

    private func shade(_ color: UIColor, _ factor: CGFloat) -> UIColor {
        var red: CGFloat = 0
        var green: CGFloat = 0
        var blue: CGFloat = 0
        var alpha: CGFloat = 0
        color.getRed(&red, green: &green, blue: &blue, alpha: &alpha)
        return UIColor(
            red: min(1, red * factor), green: min(1, green * factor),
            blue: min(1, blue * factor), alpha: alpha)
    }

    private func cornerIntersection(
        ellipse: CGRect, from start: CGPoint, to end: CGPoint,
        positiveRoot: Bool, fallback: CGPoint
    ) -> CGPoint {
        let a = ellipse.width / 2
        let b = ellipse.height / 2
        let center = CGPoint(x: ellipse.midX, y: ellipse.midY)
        let dx = end.x - start.x
        let dy = end.y - start.y
        guard a > 0, b > 0, abs(dx) > 0.0001 else { return fallback }
        let m = dy / dx
        let c = start.y - center.y - m * (start.x - center.x)
        let aa = b * b + a * a * m * m
        let bb = 2 * a * a * c * m
        let discriminant = (a * a * (b * b - c * c)) / aa + pow(bb / (2 * aa), 2)
        guard discriminant >= 0 else { return fallback }
        let root = sqrt(discriminant)
        let x = -bb / (2 * aa) + (positiveRoot ? root : -root)
        let point = CGPoint(x: x + center.x, y: m * x + c + center.y)
        return point.x.isFinite && point.y.isFinite ? point : fallback
    }

    private func sideRegions(size: CGSize, radii: [CGFloat], widths: [CGFloat]) -> [[CGPoint]] {
        let w = size.width
        let h = size.height
        let top = widths[0]
        let right = widths[1]
        let bottom = widths[2]
        let left = widths[3]
        let inner = [
            max(0, radii[0] - left), max(0, radii[1] - top),
            max(0, radii[2] - right), max(0, radii[3] - top),
            max(0, radii[4] - right), max(0, radii[5] - bottom),
            max(0, radii[6] - left), max(0, radii[7] - bottom),
        ]
        let tl = cornerIntersection(
            ellipse: CGRect(x: left, y: top, width: 2 * inner[0], height: 2 * inner[1]),
            from: .zero, to: CGPoint(x: left, y: top), positiveRoot: false, fallback: CGPoint(x: left, y: top))
        let tr = cornerIntersection(
            ellipse: CGRect(
                x: w - right - 2 * inner[2], y: top,
                width: 2 * inner[2], height: 2 * inner[3]), from: CGPoint(x: w, y: 0),
            to: CGPoint(x: w - right, y: top), positiveRoot: true, fallback: CGPoint(x: w - right, y: top))
        let br = cornerIntersection(
            ellipse: CGRect(
                x: w - right - 2 * inner[4], y: h - bottom - 2 * inner[5],
                width: 2 * inner[4], height: 2 * inner[5]), from: CGPoint(x: w, y: h),
            to: CGPoint(x: w - right, y: h - bottom), positiveRoot: true,
            fallback: CGPoint(x: w - right, y: h - bottom))
        let bl = cornerIntersection(
            ellipse: CGRect(
                x: left, y: h - bottom - 2 * inner[7],
                width: 2 * inner[6], height: 2 * inner[7]), from: CGPoint(x: 0, y: h),
            to: CGPoint(x: left, y: h - bottom), positiveRoot: false,
            fallback: CGPoint(x: left, y: h - bottom))
        return [
            [.zero, CGPoint(x: w, y: 0), tr, tl],
            [CGPoint(x: w, y: 0), CGPoint(x: w, y: h), br, tr],
            [CGPoint(x: w, y: h), CGPoint(x: 0, y: h), bl, br],
            [CGPoint(x: 0, y: h), .zero, tl, bl],
        ]
    }

    private func hasWidth(_ style: GeneratedNodeProperties) -> Bool {
        style.borderWidth != nil || style.borderTopWidth != nil || style.borderRightWidth != nil
            || style.borderBottomWidth != nil || style.borderLeftWidth != nil
    }

    func contentInsets(style: GeneratedNodeProperties, defaultBorder: Bool = false) -> UIEdgeInsets {
        if !defaultBorder && !hasWidth(style) { return .zero }
        let widthValues = style.borderWidth ?? Array(repeating: defaultBorder ? 1 : 0, count: 4)
        let styleValues = style.decodedBorderStyle ?? Array(repeating: .solid, count: 4)
        let sideStyles = [
            style.decodedBorderTopStyle, style.decodedBorderRightStyle, style.decodedBorderBottomStyle,
            style.decodedBorderLeftStyle,
        ]
        let sideWidths = [style.borderTopWidth, style.borderRightWidth, style.borderBottomWidth, style.borderLeftWidth]
        let widths = (0..<4).map { index -> CGFloat in
            let line = sideStyles[index] ?? styleValues[index]
            if line == .none || line == .hidden { return 0 }
            return sideWidths[index] ?? widthValues[index]
        }
        return UIEdgeInsets(top: widths[0], left: widths[3], bottom: widths[2], right: widths[1])
    }

    private func draw(
        _ context: CGContext, _ bounds: CGRect, _ radii: [CGFloat],
        _ widths: [CGFloat], _ colors: [UIColor], _ styles: [BorderStyle]
    ) {
        guard widths.contains(where: { $0 > 0 }) else { return }
        context.saveGState()
        context.addPath(path(bounds, radii).cgPath)
        context.addPath(insetPath(bounds, radii, widths, 1).cgPath)
        context.clip(using: .evenOdd)
        if styles.allSatisfy({ $0 == .solid }),
            colors.allSatisfy({ $0.isEqual(colors[0]) })
        {
            context.setFillColor(colors[0].cgColor)
            context.fill(bounds)
            context.restoreGState()
            return
        }
        if styles[0] == .dashed || styles[0] == .dotted,
            styles.allSatisfy({ $0 == styles[0] }),
            colors.allSatisfy({ $0.isEqual(colors[0]) }),
            widths.allSatisfy({ abs($0 - widths[0]) < 0.001 }),
            radii.contains(where: { $0 > 0.001 })
        {
            let dash = widths[0] * (styles[0] == .dotted ? 1 : 3)
            context.setStrokeColor(colors[0].cgColor)
            context.setLineWidth(widths[0])
            context.setLineDash(phase: 0, lengths: [dash, dash])
            context.addPath(insetPath(bounds, radii, widths, 0.5).cgPath)
            context.strokePath()
            context.restoreGState()
            return
        }
        let regions = sideRegions(size: bounds.size, radii: radii, widths: widths)
        let rounded = radii.contains { $0 > 0.001 }
        let maximumWidth = widths.max() ?? 0
        for side in 0..<4 where widths[side] > 0 && styles[side] != .none && styles[side] != .hidden {
            context.saveGState()
            context.addLines(between: regions[side])
            context.closePath()
            context.clip()
            let color = colors[side]
            let style = styles[side]
            func band(_ start: CGFloat, _ end: CGFloat, _ paint: UIColor) {
                context.saveGState()
                context.addPath(insetPath(bounds, radii, widths, start).cgPath)
                context.addPath(insetPath(bounds, radii, widths, end).cgPath)
                context.clip(using: .evenOdd)
                context.setFillColor(paint.cgColor)
                context.fill(bounds)
                context.restoreGState()
            }
            func stroke(_ fraction: CGFloat, _ lineWidth: CGFloat, _ paint: UIColor) {
                context.setStrokeColor(paint.cgColor)
                context.setLineWidth(lineWidth)
                context.addPath(insetPath(bounds, radii, widths, fraction).cgPath)
                context.strokePath()
            }
            switch style {
            case .dashed, .dotted:
                let line = widths[side]
                context.setStrokeColor(color.cgColor)
                context.setLineCap(.butt)
                if rounded {
                    context.setLineWidth(maximumWidth)
                    let dash = (style == .dotted ? 1 : 3) * line
                    context.setLineDash(phase: 0, lengths: [dash, dash])
                    context.addPath(insetPath(bounds, radii, widths, 0.5).cgPath)
                    context.strokePath()
                } else {
                    let length = side.isMultiple(of: 2) ? bounds.width : bounds.height
                    let sectionLength = max(line, 1) * (style == .dotted ? 2 : 6) * 0.5
                    let count = Int((length / sectionLength - 0.5) * 0.5) * 2 + 1
                    if count > 1 {
                        let dash = length / CGFloat(count)
                        context.setLineDash(phase: 0, lengths: [dash, dash])
                    }
                    let center = line * 0.5
                    switch side {
                    case 0:
                        context.move(to: CGPoint(x: 0, y: center))
                        context.addLine(to: CGPoint(x: bounds.width, y: center))
                    case 1:
                        context.move(to: CGPoint(x: bounds.width - center, y: 0))
                        context.addLine(to: CGPoint(x: bounds.width - center, y: bounds.height))
                    case 2:
                        context.move(to: CGPoint(x: bounds.width, y: bounds.height - center))
                        context.addLine(to: CGPoint(x: 0, y: bounds.height - center))
                    default:
                        context.move(to: CGPoint(x: center, y: bounds.height))
                        context.addLine(to: CGPoint(x: center, y: 0))
                    }
                    context.setLineWidth(line)
                    context.strokePath()
                }
                context.setLineDash(phase: 0, lengths: [])
            case .double:
                stroke(1 / 6, widths[side] / 3, color)
                stroke(5 / 6, widths[side] / 3, color)
            case .groove, .ridge:
                let darkFirst = (side == 0 || side == 3) == (style == .groove)
                stroke(0.25, widths[side] / 2, darkFirst ? shade(color, 0.618) : color)
                stroke(0.75, widths[side] / 2, darkFirst ? color : shade(color, 0.618))
            case .inset, .outset:
                let dark = (side == 0 || side == 3) == (style == .inset)
                band(0, 1, dark ? shade(color, 0.618) : color)
            default:
                band(0, 1, color)
            }
            context.restoreGState()
        }
        context.restoreGState()
    }

    func update(
        view: UIView, style: GeneratedNodeProperties, defaultRadius: CGFloat = 0,
        defaultBorder: Bool = false, clipsContent: Bool
    ) {
        let bounds = view.bounds
        guard bounds.width > 0, bounds.height > 0 else { return }
        let shapedCorners =
            defaultRadius != 0 || style.borderRadius != nil || style.borderTopLeftRadius != nil
            || style.borderTopRightRadius != nil || style.borderBottomLeftRadius != nil
            || style.borderBottomRightRadius != nil
        let needsMask = clipsContent && !(view is UIScrollView) && (shapedCorners || !view.clipsToBounds)
        let needsBorder = defaultBorder || hasWidth(style)
        if !needsMask, let clipLayer {
            if view.layer.mask === clipLayer { view.layer.mask = nil }
            self.clipLayer = nil
        }
        borderLayer?.removeFromSuperlayer()
        guard needsMask || needsBorder else {
            borderLayer = nil
            return
        }
        let radius = scaledRadii(radii(style, fallback: defaultRadius, size: bounds.size), size: bounds.size)
        if needsMask {
            let mask = clipLayer ?? CAShapeLayer()
            clipLayer = mask
            mask.frame = bounds
            mask.path = path(bounds, radius).cgPath
            view.layer.mask = mask
        }
        guard needsBorder else { return }
        let widthValues = style.borderWidth ?? Array(repeating: defaultBorder ? 1 : 0, count: 4)
        let colorValues = style.borderColor ?? Array(repeating: defaultBorder ? "#e1e9e3" : "#000000", count: 4)
        let styleValues = style.decodedBorderStyle ?? Array(repeating: .solid, count: 4)
        let sideStyles = [
            style.decodedBorderTopStyle, style.decodedBorderRightStyle, style.decodedBorderBottomStyle,
            style.decodedBorderLeftStyle,
        ]
        let sideWidths = [style.borderTopWidth, style.borderRightWidth, style.borderBottomWidth, style.borderLeftWidth]
        let sideColors = [style.borderTopColor, style.borderRightColor, style.borderBottomColor, style.borderLeftColor]
        var widths = [CGFloat]()
        var colors = [UIColor]()
        var styles = [BorderStyle]()
        for i in 0..<4 {
            let line = sideStyles[i] ?? styleValues[i]
            styles.append(line)
            widths.append(
                line == .none || line == .hidden
                    ? 0 : (sideWidths[i] ?? widthValues[i]))
            let hex = sideColors[i] ?? colorValues[i]
            colors.append(UIColor(templateXHex: hex) ?? .black)
        }
        if widths.contains(where: { $0 > 0 }) {
            let borderLayer = self.borderLayer ?? CALayer()
            self.borderLayer = borderLayer
            borderLayer.frame = bounds
            borderLayer.contentsScale = UIScreen.main.scale
            let renderer = UIGraphicsImageRenderer(size: bounds.size)
            let image = renderer.image { imageContext in
                draw(imageContext.cgContext, bounds, radius, widths, colors, styles)
            }
            borderLayer.contents = image.cgImage
            if clipsContent {
                view.layer.addSublayer(borderLayer)
            } else {
                view.layer.insertSublayer(borderLayer, at: 0)
            }
        }
    }
}
