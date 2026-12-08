import UIKit

@MainActor
final class TXTabsUI: TXPlatformUI {
    var onChange: ((Int) -> Void)?
    var onHorizontalDragChanged: ((Bool) -> Void)?
    var onActiveTabChanged: (() -> Void)?

    private var titles: [String] = []
    private var tabButtons: [UIButton] = []
    private var selectedIndex: Int = 0
    private var isProgrammaticScroll = false
    private var lastReportedIndex: Int = 0

    private lazy var rootContainer: TXContainerView = {
        let view = TXContainerView()
        view.clipsToBounds = true
        return view
    }()

    private lazy var tabBarScrollView: UIScrollView = {
        let view = UIScrollView()
        view.showsHorizontalScrollIndicator = false
        view.showsVerticalScrollIndicator = false
        view.backgroundColor = .clear
        view.contentInsetAdjustmentBehavior = .never
        return view
    }()

    private lazy var indicatorView: UIView = {
        let view = UIView()
        view.layer.cornerRadius = 1.5
        return view
    }()

    private lazy var separatorView: UIView = {
        let view = UIView()
        view.backgroundColor = UIColor(white: 0, alpha: 0.06)
        return view
    }()

    fileprivate lazy var pagerScrollView: UIScrollView = {
        let view = UIScrollView()
        view.isPagingEnabled = true
        view.showsHorizontalScrollIndicator = false
        view.showsVerticalScrollIndicator = false
        view.bounces = false
        view.isDirectionalLockEnabled = true
        view.contentInsetAdjustmentBehavior = .never
        view.delegate = pagerDelegate
        return view
    }()

    private lazy var pagerDelegate = TXTabsPagerDelegate(self)

    override var childContainer: UIView? { pagerScrollView }

    var activeChildScrollView: UIScrollView? {
        let pages = pagerScrollView.subviews
        guard pages.indices.contains(selectedIndex) else { return nil }
        return findPrimaryVerticalScrollView(in: pages[selectedIndex])
    }

    override func makeView(imageLoader: TXImageLoader, components: TXNativeComponentRegistry) throws -> UIView {
        rootContainer.addSubview(tabBarScrollView)
        tabBarScrollView.addSubview(indicatorView)
        rootContainer.addSubview(separatorView)
        rootContainer.addSubview(pagerScrollView)
        return rootContainer
    }

    override func updateComponent(components: TXNativeComponentRegistry) {
        let props = node.typed.tabsProperties
        let barHeight = max(28, CGFloat(props.tabBarHeight))
        let bounds = CGRect(origin: .zero, size: node.frame.size)
        tabBarScrollView.frame = CGRect(x: 0, y: 0, width: bounds.width, height: barHeight)
        separatorView.frame = CGRect(x: 0, y: barHeight - 0.5, width: bounds.width, height: 0.5)
        let contentHeight = max(0, bounds.height - barHeight)
        pagerScrollView.frame = CGRect(x: 0, y: barHeight, width: bounds.width, height: contentHeight)

        let parsedTitles = props.titles
            .split(separator: ",")
            .map { $0.trimmingCharacters(in: .whitespaces) }
            .filter { !$0.isEmpty }
        let pageCount = max(parsedTitles.count, node.children.count)
        let effectiveTitles: [String] = (0..<pageCount).map { idx in
            parsedTitles.indices.contains(idx) ? parsedTitles[idx] : "Tab \(idx + 1)"
        }
        if effectiveTitles != titles {
            rebuildTabButtons(effectiveTitles)
        }
        let targetIndex = max(0, min(Int(props.selectedIndex), max(0, pageCount - 1)))
        if targetIndex != selectedIndex {
            selectedIndex = targetIndex
            lastReportedIndex = targetIndex
            scrollToPage(selectedIndex, animated: false)
        }
        layoutTabBar(barHeight: barHeight, props: props)
        layoutPages(width: bounds.width, height: contentHeight)
    }

    private func rebuildTabButtons(_ newTitles: [String]) {
        titles = newTitles
        for btn in tabButtons { btn.removeFromSuperview() }
        tabButtons.removeAll()
        for (idx, title) in newTitles.enumerated() {
            let button = UIButton(type: .custom)
            button.tag = idx
            button.setTitle(title, for: .normal)
            button.addTarget(self, action: #selector(handleTabTap(_:)), for: .touchUpInside)
            tabBarScrollView.addSubview(button)
            tabButtons.append(button)
        }
        tabBarScrollView.bringSubviewToFront(indicatorView)
    }

    private func layoutTabBar(barHeight: CGFloat, props: TXGeneratedTabsProperties) {
        let activeColor = UIColor(templateXHex: props.activeTextColor) ?? UIColor(white: 0.12, alpha: 1)
        let inactiveColor = UIColor(templateXHex: props.inactiveTextColor) ?? UIColor(white: 0.55, alpha: 1)
        indicatorView.backgroundColor = UIColor(templateXHex: props.indicatorColor) ?? .systemRed
        var x: CGFloat = 12
        let spacing: CGFloat = 6
        for (idx, button) in tabButtons.enumerated() {
            let isSelected = idx == selectedIndex
            button.titleLabel?.font = UIFont.systemFont(ofSize: isSelected ? 16 : 15, weight: isSelected ? .bold : .medium)
            button.setTitleColor(isSelected ? activeColor : inactiveColor, for: .normal)
            let textWidth = (button.title(for: .normal) as NSString?)?.size(
                withAttributes: [.font: UIFont.systemFont(ofSize: 16, weight: .bold)]).width ?? 40
            let buttonWidth = ceil(textWidth) + 20
            button.frame = CGRect(x: x, y: 0, width: buttonWidth, height: barHeight - 4)
            x += buttonWidth + spacing
        }
        tabBarScrollView.contentSize = CGSize(width: max(tabBarScrollView.bounds.width, x + 6), height: barHeight)
        updateIndicatorFrame(barHeight: barHeight, animated: false)
    }

    private func updateIndicatorFrame(barHeight: CGFloat, animated: Bool) {
        guard tabButtons.indices.contains(selectedIndex) else {
            indicatorView.isHidden = true
            return
        }
        indicatorView.isHidden = false
        let button = tabButtons[selectedIndex]
        let indicatorWidth: CGFloat = min(22, max(16, button.bounds.width - 24))
        let targetFrame = CGRect(
            x: button.frame.midX - indicatorWidth / 2, y: barHeight - 4.5, width: indicatorWidth, height: 3)
        if animated {
            UIView.animate(withDuration: 0.2) { self.indicatorView.frame = targetFrame }
        } else {
            indicatorView.frame = targetFrame
        }
    }

    func layoutPages(width: CGFloat, height: CGFloat) {
        let pages = pagerScrollView.subviews
        for (idx, page) in pages.enumerated() {
            let target = CGRect(x: CGFloat(idx) * width, y: 0, width: width, height: height)
            if page.frame != target { page.frame = target }
        }
        let targetContentSize = CGSize(width: CGFloat(max(1, pages.count)) * width, height: height)
        if pagerScrollView.contentSize != targetContentSize {
            pagerScrollView.contentSize = targetContentSize
        }
        let expectedOffsetX = CGFloat(selectedIndex) * width
        if !pagerScrollView.isDragging, !pagerScrollView.isDecelerating,
            abs(pagerScrollView.contentOffset.x - expectedOffsetX) > 0.5
        {
            isProgrammaticScroll = true
            pagerScrollView.setContentOffset(CGPoint(x: expectedOffsetX, y: 0), animated: false)
            isProgrammaticScroll = false
        }
    }

    private func scrollToPage(_ index: Int, animated: Bool) {
        let width = pagerScrollView.bounds.width
        guard width > 0 else { return }
        isProgrammaticScroll = true
        pagerScrollView.setContentOffset(CGPoint(x: CGFloat(index) * width, y: 0), animated: animated)
        if !animated { isProgrammaticScroll = false }
    }

    @objc private func handleTabTap(_ sender: UIButton) {
        selectTab(sender.tag, scrollPager: true, emitEvent: true)
    }

    fileprivate func selectTab(_ index: Int, scrollPager: Bool, emitEvent: Bool) {
        let clamped = max(0, min(index, max(0, titles.count - 1)))
        let changed = clamped != selectedIndex
        selectedIndex = clamped
        let props = node.typed.tabsProperties
        let barHeight = max(28, CGFloat(props.tabBarHeight))
        layoutTabBar(barHeight: barHeight, props: props)
        updateIndicatorFrame(barHeight: barHeight, animated: true)
        if tabButtons.indices.contains(clamped) {
            tabBarScrollView.scrollRectToVisible(tabButtons[clamped].frame.insetBy(dx: -24, dy: 0), animated: true)
        }
        if scrollPager { scrollToPage(clamped, animated: true) }
        if changed { onActiveTabChanged?() }
        if emitEvent, clamped != lastReportedIndex {
            lastReportedIndex = clamped
            onChange?(clamped)
        }
    }

    fileprivate func handlePagerScrollDidEnd() {
        isProgrammaticScroll = false
        onHorizontalDragChanged?(false)
        let width = pagerScrollView.bounds.width
        guard width > 0 else { return }
        let page = Int(round(pagerScrollView.contentOffset.x / width))
        selectTab(page, scrollPager: false, emitEvent: true)
    }

    fileprivate func handlePagerWillBeginDragging() {
        isProgrammaticScroll = false
        onHorizontalDragChanged?(true)
    }

    private func findPrimaryVerticalScrollView(in root: UIView) -> UIScrollView? {
        if let cv = root as? UICollectionView { return cv }
        if let sv = root as? UIScrollView, sv !== pagerScrollView, sv !== tabBarScrollView { return sv }
        for subview in root.subviews {
            if let found = findPrimaryVerticalScrollView(in: subview) { return found }
        }
        return nil
    }

    override func release() {
        pagerScrollView.delegate = nil
        onChange = nil
        onHorizontalDragChanged = nil
        onActiveTabChanged = nil
        super.release()
    }
}

@MainActor
private final class TXTabsPagerDelegate: NSObject, UIScrollViewDelegate {
    private weak var owner: TXTabsUI?
    init(_ owner: TXTabsUI) { self.owner = owner }

    func scrollViewWillBeginDragging(_ scrollView: UIScrollView) {
        owner?.handlePagerWillBeginDragging()
    }

    func scrollViewDidEndDecelerating(_ scrollView: UIScrollView) {
        owner?.handlePagerScrollDidEnd()
    }

    func scrollViewDidEndDragging(_ scrollView: UIScrollView, willDecelerate decelerate: Bool) {
        if !decelerate { owner?.handlePagerScrollDidEnd() }
    }

    func scrollViewDidEndScrollingAnimation(_ scrollView: UIScrollView) {
        owner?.handlePagerScrollDidEnd()
    }
}
