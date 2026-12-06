import UIKit

@MainActor
final class TXViewStyler {
    func apply(_ ui: TXPlatformUI, to view: UIView) {
        let node = ui.node
        view.isHidden = node.typed.display == "none"
        view.layer.opacity = Float(node.typed.opacity)
        let backgroundView = (view as? TXNativeCardView)?.contentView ?? view
        if let color = UIColor(templateXHex: node.typed.backgroundColor) {
            backgroundView.backgroundColor = color
        } else if node.type == "Divider" {
            backgroundView.backgroundColor = UIColor(templateXHex: node.typed.dividerColor)
        } else if node.type == "Card" {
            backgroundView.backgroundColor = .white
        } else if node.type == "Button" {
            backgroundView.backgroundColor = UIColor(red: 0x24 / 255, green: 0x5d / 255, blue: 0x4c / 255, alpha: 1)
        } else {
            backgroundView.backgroundColor = .clear
        }

        let radius =
            node.typed.borderRadius?.first?.horizontal.resolve(view.bounds.width)
            ?? (node.type == "Card" ? 12 : node.type == "Button" ? 10 : 0)
        let clipsContent = node.typed.overflow != "visible"
        if let card = view as? TXNativeCardView {
            card.configure(radius: radius, clipsContent: clipsContent)
        } else {
            view.layer.cornerRadius = radius
            view.clipsToBounds = clipsContent
        }
        (view as? TXNativeCardView)?.layoutIfNeeded()
        let paintView = (view as? TXNativeCardView)?.contentView ?? view
        ui.border.update(
            view: paintView, style: node.typed, defaultRadius: radius,
            defaultBorder: node.type == "Card", clipsContent: clipsContent)
        if let image = view as? TXNativeImageView {
            let insets = ui.border.contentInsets(style: node.typed)
            image.configureBorder(
                insets: insets,
                contentPath: ui.border.contentPath(style: node.typed, bounds: image.bounds, widths: insets))
            image.layoutIfNeeded()
        }
        if let card = view as? TXNativeCardView {
            card.shadowShape = ui.border.outlinePath(style: node.typed, bounds: card.bounds, defaultRadius: radius)
            card.layer.shadowPath = card.shadowShape
            card.layer.shadowOpacity = node.typed.boxShadow == nil ? Float(0x14) / 255 : 0
        }
        ui.shadow.update(view: view, style: node.typed, border: ui.border, defaultRadius: radius)
    }
}
