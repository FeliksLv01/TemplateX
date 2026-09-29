import UIKit

public final class TXNativeCardView: UIView {
    public override init(frame: CGRect) {
        super.init(frame: frame)
        configure()
    }

    required init?(coder: NSCoder) {
        super.init(coder: coder)
        configure()
    }

    private func configure() {
        backgroundColor = .white
        layer.cornerRadius = 12
        layer.borderWidth = 1
        layer.borderColor = UIColor(red: CGFloat(225) / 255, green: CGFloat(233) / 255, blue: CGFloat(227) / 255, alpha: 1).cgColor
        layer.shadowColor = UIColor(red: CGFloat(23) / 255, green: CGFloat(59) / 255, blue: CGFloat(54) / 255, alpha: 1).cgColor
        layer.shadowOpacity = 0.08
        layer.shadowRadius = 8
        layer.shadowOffset = CGSize(width: 0, height: 3)
    }
}
