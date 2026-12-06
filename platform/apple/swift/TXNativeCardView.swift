import UIKit

public final class TXNativeCardView: UIView {
    public private(set) lazy var contentView: UIView = {
        let view = UIView(frame: .zero)
        view.backgroundColor = .white
        return view
    }()
    var shadowShape: CGPath?

    public override init(frame: CGRect) {
        super.init(frame: frame)
        configure()
    }

    required init?(coder: NSCoder) {
        super.init(coder: coder)
        configure()
    }

    func resetForReuse() {
        shadowShape = nil
        for child in subviews where child !== contentView { child.removeFromSuperview() }
        for child in contentView.subviews { child.removeFromSuperview() }
        contentView.backgroundColor = .white
        configure()
    }

    private func configure() {
        backgroundColor = .clear
        layer.cornerRadius = 0
        layer.masksToBounds = false
        layer.shadowColor =
            UIColor(red: CGFloat(23) / 255, green: CGFloat(59) / 255, blue: CGFloat(54) / 255, alpha: 1).cgColor
        layer.shadowOpacity = Float(0x14) / 255
        layer.shadowRadius = 8
        layer.shadowOffset = CGSize(width: 0, height: 3)
        if contentView.superview !== self { addSubview(contentView) }
        configure(radius: 12, clipsContent: true)
    }

    public func configure(radius: CGFloat, clipsContent: Bool) {
        layer.cornerRadius = radius
        contentView.layer.cornerRadius = radius
        contentView.clipsToBounds = clipsContent
        setNeedsLayout()
    }

    public override func layoutSubviews() {
        super.layoutSubviews()
        contentView.frame = bounds
        layer.shadowPath = shadowShape ?? UIBezierPath(roundedRect: bounds, cornerRadius: 12).cgPath
    }
}
