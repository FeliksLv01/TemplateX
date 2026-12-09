import UIKit

@MainActor
class ControlComponent: Component {
    var onControlEvent: ((String, [String: Any]) -> Void)?

    override func updateEvent(interaction: NodeInteraction, requiresEventHandle: Bool) {
        (view as? UIControl)?.isEnabled = !node.typed.disabled
    }

    override func release() {
        onControlEvent = nil
        super.release()
    }
}

@MainActor
final class SwitchComponent: ControlComponent {
    private lazy var toggle: UISwitch = {
        let control = UISwitch()
        control.addAction(
            UIAction { [weak self] _ in
                guard let self, self.toggle.isEnabled else { return }
                self.onControlEvent?(self.node.typed.changeAction, ["checked": self.toggle.isOn])
            }, for: .valueChanged)
        return control
    }()

    override func makeView(imageLoader: TemplateImageLoader, components: TemplateComponentRegistry) throws -> UIView {
        toggle
    }

    override func updateComponent(components: TemplateComponentRegistry) {
        let p = node.typed.switchProperties
        toggle.setOn(p.checked, animated: false)
        toggle.onTintColor = UIColor(templateXHex: p.onColor)
        toggle.tintColor = UIColor(templateXHex: p.offColor)
        toggle.thumbTintColor = UIColor(templateXHex: p.thumbColor)
        toggle.accessibilityLabel = p.description
    }
}

@MainActor
final class SliderComponent: ControlComponent {
    private lazy var slider: UISlider = {
        let control = UISlider()
        control.addAction(UIAction { [weak self] _ in self?.sendValue(finished: false) }, for: .valueChanged)
        control.addAction(
            UIAction { [weak self] _ in self?.sendValue(finished: true) },
            for: [.touchUpInside, .touchUpOutside, .touchCancel])
        return control
    }()

    override func makeView(imageLoader: TemplateImageLoader, components: TemplateComponentRegistry) throws -> UIView {
        slider
    }

    private func snapped(_ value: CGFloat) -> CGFloat {
        let p = node.typed.sliderProperties
        let limit = max(p.min, p.max)
        let clamped = min(limit, max(p.min, value))
        guard let step = p.step, step > 0 else { return clamped }
        return p.min + min(((clamped - p.min) / step).rounded(), floor((limit - p.min) / step + 1e-10)) * step
    }

    private func sendValue(finished: Bool) {
        guard slider.isEnabled else { return }
        let value = snapped(CGFloat(slider.value))
        slider.setValue(Float(value), animated: false)
        onControlEvent?(finished ? node.typed.changeEndAction : node.typed.changeAction, ["value": Double(value)])
    }

    override func updateComponent(components: TemplateComponentRegistry) {
        let p = node.typed.sliderProperties
        slider.minimumValue = Float(p.min)
        slider.maximumValue = Float(max(p.min, p.max))
        slider.setValue(Float(snapped(p.value)), animated: false)
        slider.minimumTrackTintColor = UIColor(templateXHex: p.activeTrackColor)
        slider.maximumTrackTintColor = UIColor(templateXHex: p.inactiveTrackColor)
        slider.thumbTintColor = UIColor(templateXHex: p.thumbColor)
        slider.accessibilityLabel = p.description
    }
}

@MainActor
final class DividerComponent: Component {
    override func makeView(imageLoader: TemplateImageLoader, components: TemplateComponentRegistry) throws -> UIView {
        UIView()
    }
}
