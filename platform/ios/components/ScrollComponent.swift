import UIKit

@MainActor
final class NestedScrollView: UIScrollView, UIGestureRecognizerDelegate {
    var shouldAllowSimultaneous: ((UIGestureRecognizer) -> Bool)?

    func gestureRecognizer(
        _ gestureRecognizer: UIGestureRecognizer,
        shouldRecognizeSimultaneouslyWith otherGestureRecognizer: UIGestureRecognizer
    ) -> Bool {
        shouldAllowSimultaneous?(otherGestureRecognizer) ?? false
    }
}

@MainActor
final class ScrollComponent: Component {
    private var isAdjustingOffset = false
    private weak var nestedTabs: TabsComponent?
    private lazy var scrollDelegate = ScrollCoordinator(self)

    private lazy var scrollView: NestedScrollView = {
        let view = NestedScrollView()
        view.backgroundColor = .clear
        view.clipsToBounds = true
        view.isDirectionalLockEnabled = true
        view.contentInsetAdjustmentBehavior = .never
        view.delegate = scrollDelegate
        view.shouldAllowSimultaneous = { [weak self] other in
            self?.shouldRecognizeSimultaneously(with: other) ?? false
        }
        return view
    }()

    override func makeView(imageLoader: TemplateImageLoader, components: TemplateComponentRegistry) throws -> UIView {
        scrollView
    }

    func attachNestedTabs(_ tabs: TabsComponent?) {
        guard nestedTabs !== tabs else { return }
        nestedTabs = tabs
        tabs?.onHorizontalDragChanged = { [weak self] dragging in
            self?.scrollView.isScrollEnabled = !dragging
        }
        tabs?.onActiveTabChanged = { [weak self] in
            self?.syncInnerAfterTabSwitch()
        }
    }

    private func shouldRecognizeSimultaneously(with other: UIGestureRecognizer) -> Bool {
        guard node.typed.scrollProperties.orientation != "horizontal",
            let inner = nestedTabs?.activeChildScrollView,
            other.view === inner
        else { return false }
        return true
    }

    private var criticalOffsetY: CGFloat {
        max(0, scrollView.contentSize.height - scrollView.bounds.height)
    }

    fileprivate func handleOuterDidScroll() {
        guard !isAdjustingOffset, node.typed.scrollProperties.orientation != "horizontal",
            let inner = nestedTabs?.activeChildScrollView
        else { return }
        let critical = criticalOffsetY
        guard critical > 0.5 else { return }
        isAdjustingOffset = true
        defer { isAdjustingOffset = false }
        if inner.contentOffset.y > 0.5 {
            if abs(scrollView.contentOffset.y - critical) > 0.5 {
                scrollView.contentOffset = CGPoint(x: 0, y: critical)
            }
        } else if scrollView.contentOffset.y > critical {
            scrollView.contentOffset = CGPoint(x: 0, y: critical)
        }
    }

    func handleInnerDidScroll(_ inner: UIScrollView) {
        guard !isAdjustingOffset, node.typed.scrollProperties.orientation != "horizontal",
            inner === nestedTabs?.activeChildScrollView
        else { return }
        let critical = criticalOffsetY
        guard critical > 0.5 else { return }
        guard inner.isTracking || inner.isDecelerating || scrollView.isTracking || scrollView.isDecelerating else {
            return
        }
        isAdjustingOffset = true
        defer { isAdjustingOffset = false }
        if scrollView.contentOffset.y < critical - 0.5 {
            if inner.contentOffset.y > 0.5 {
                inner.contentOffset = CGPoint(x: inner.contentOffset.x, y: 0)
            }
        } else if inner.contentOffset.y <= 0 {
            if inner.contentOffset.y < 0 {
                inner.contentOffset = CGPoint(x: inner.contentOffset.x, y: 0)
            }
        } else if abs(scrollView.contentOffset.y - critical) > 0.5 {
            scrollView.contentOffset = CGPoint(x: 0, y: critical)
        }
    }

    private func syncInnerAfterTabSwitch() {
        guard !isAdjustingOffset, let inner = nestedTabs?.activeChildScrollView else { return }
        if scrollView.contentOffset.y < criticalOffsetY - 0.5, inner.contentOffset.y > 0.5 {
            isAdjustingOffset = true
            inner.setContentOffset(.zero, animated: false)
            isAdjustingOffset = false
        }
    }

    override func updateComponent(components: TemplateComponentRegistry) {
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

    override func release() {
        scrollView.delegate = nil
        scrollView.shouldAllowSimultaneous = nil
        nestedTabs = nil
        super.release()
    }
}

@MainActor
private final class ScrollCoordinator: NSObject, UIScrollViewDelegate {
    private weak var owner: ScrollComponent?
    init(_ owner: ScrollComponent) { self.owner = owner }

    func scrollViewDidScroll(_ scrollView: UIScrollView) {
        owner?.handleOuterDidScroll()
    }
}
