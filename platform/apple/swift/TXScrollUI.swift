import UIKit

@MainActor
final class TXScrollUI: TXPlatformUI {
    private lazy var scrollView: UIScrollView = {
        let view = UIScrollView()
        view.backgroundColor = .clear
        view.clipsToBounds = true
        view.isDirectionalLockEnabled = true
        view.contentInsetAdjustmentBehavior = .never
        return view
    }()

    override func makeView(imageLoader: TXImageLoader, components: TXNativeComponentRegistry) throws -> UIView {
        scrollView
    }

    override func updateComponent(components: TXNativeComponentRegistry) {
        let horizontal = node.typed.scrollProperties.orientation == "horizontal"
        let frames = childFrames?() ?? []
        let extent = frames.reduce(CGSize.zero) { size, frame in
            CGSize(width: max(size.width, frame.maxX), height: max(size.height, frame.maxY))
        }
        let insets = border.contentInsets(style: node.typed)
        let padding = CGFloat(node.typed.padding)
        let enabled = node.typed.scrollProperties.scrollBarEnable
        scrollView.showsHorizontalScrollIndicator = enabled && horizontal
        scrollView.showsVerticalScrollIndicator = enabled && !horizontal
        scrollView.contentSize = CGSize(
            width: horizontal ? max(node.frame.width, extent.width + padding + insets.right) : node.frame.width,
            height: horizontal ? node.frame.height : max(node.frame.height, extent.height + padding + insets.bottom))
        let offset = scrollView.contentOffset
        scrollView.contentOffset = CGPoint(
            x: horizontal ? max(0, min(offset.x, scrollView.contentSize.width - node.frame.width)) : 0,
            y: horizontal ? 0 : max(0, min(offset.y, scrollView.contentSize.height - node.frame.height)))
    }
}
