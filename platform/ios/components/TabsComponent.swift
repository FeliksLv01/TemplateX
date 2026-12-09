import UIKit

@MainActor
final class TabsComponent: Component {
    var onChange: ((Int) -> Void)?
    var onHorizontalDragChanged: ((Bool) -> Void)?
    var onActiveTabChanged: (() -> Void)?

    var setPageWindowActive: ((String, Bool) -> Void)?
    var windowActive = true { didSet { updatePageWindows() } }

    private var activePageIndices: Set<Int> = []
    private var knownPages: [String] = []

    private func visiblePageIndices() -> Set<Int> {
        guard windowActive else { return [] }
        var visible: Set<Int> = []
        if node.children.indices.contains(selectedIndex) { visible.insert(selectedIndex) }

        let width = pagerScrollView.bounds.width
        guard width > 0 else { return visible }
        let height = max(1, pagerScrollView.bounds.height)
        for index in node.children.indices {
            let pageFrame = CGRect(x: CGFloat(index) * width, y: 0, width: width, height: height)
            if pagerScrollView.bounds.intersects(pageFrame) { visible.insert(index) }
        }
        return visible
    }

    private func updatePageWindows() {
        let visible = visiblePageIndices()
        guard knownPages != node.children || visible != activePageIndices else { return }

        // New pages need an initial window state. Match retained pages by ID across reorders.
        let previous = Dictionary(
            uniqueKeysWithValues: knownPages.enumerated().map {
                ($0.element, activePageIndices.contains($0.offset))
            })
        knownPages = node.children
        activePageIndices = visible
        for active in [false, true] {
            for (index, page) in knownPages.enumerated()
            where visible.contains(index) == active && previous[page] != active {
                setPageWindowActive?(page, active)
            }
        }
    }

    private var titles: [String] = []
    private var tabButtons: [UIButton] = []
    private var selectedIndex: Int = 0
    private var lastSelectedProperty: Int?
    private var isDraggingPage = false
    private var isProgrammaticScroll = false
    private var lastReportedIndex: Int = 0

    private lazy var rootContainer: ContainerView = {
        let view = ContainerView()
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
        let view = PageScrollView()
        view.isPagingEnabled = true
        view.showsHorizontalScrollIndicator = false
        view.showsVerticalScrollIndicator = false
        view.bounces = false
        view.isDirectionalLockEnabled = true
        view.contentInsetAdjustmentBehavior = .never
        view.delegate = pagerDelegate
        return view
    }()

    private lazy var pagerDelegate = TabsPagerDelegate(self)

    override var childContainer: UIView? { pagerScrollView }

    var activeChildScrollView: UIScrollView? {
        let pages = pagerScrollView.subviews
        guard pages.indices.contains(selectedIndex) else { return nil }
        return findPrimaryVerticalScrollView(in: pages[selectedIndex])
    }

    override func makeView(imageLoader: TemplateImageLoader, components: TemplateComponentRegistry) throws -> UIView {
        rootContainer.addSubview(tabBarScrollView)
        tabBarScrollView.addSubview(indicatorView)
        rootContainer.addSubview(separatorView)
        rootContainer.addSubview(pagerScrollView)
        return rootContainer
    }

    override func updateComponent(components: TemplateComponentRegistry) {
        let props = node.typed.tabsProperties
        let barHeight = max(28, CGFloat(props.tabBarHeight))
        configureContainerFrames(barHeight: barHeight)
        syncTitles(props.titles)
        syncSelectedIndex(Int(props.selectedIndex))

        layoutTabBar(barHeight: barHeight, props: props)
        layoutPages(width: pagerScrollView.bounds.width, height: pagerScrollView.bounds.height)
        updatePageWindows()
    }

    private func configureContainerFrames(barHeight: CGFloat) {
        let bounds = CGRect(origin: .zero, size: node.frame.size)
        tabBarScrollView.frame = CGRect(x: 0, y: 0, width: bounds.width, height: barHeight)
        separatorView.frame = CGRect(x: 0, y: barHeight - 0.5, width: bounds.width, height: 0.5)
        let contentHeight = max(0, bounds.height - barHeight)
        pagerScrollView.frame = CGRect(x: 0, y: barHeight, width: bounds.width, height: contentHeight)
    }

    private func syncTitles(_ rawTitles: String) {
        let parsedTitles =
            rawTitles
            .split(separator: ",")
            .map { $0.trimmingCharacters(in: .whitespaces) }
            .filter { !$0.isEmpty }
        let pageCount = max(parsedTitles.count, node.children.count)
        let effectiveTitles: [String] = (0..<pageCount).map { index in
            parsedTitles.indices.contains(index) ? parsedTitles[index] : "Tab \(index + 1)"
        }
        if effectiveTitles != titles {
            rebuildTabButtons(effectiveTitles)
        }
    }

    private func syncSelectedIndex(_ property: Int) {
        let pageCount = titles.count
        let targetIndex = max(0, min(property, pageCount - 1))
        // List window batches can arrive before Core echoes a local page change.
        if lastSelectedProperty != targetIndex || selectedIndex >= pageCount {
            lastSelectedProperty = targetIndex
            if selectedIndex != targetIndex {
                selectedIndex = targetIndex
                lastReportedIndex = targetIndex
                scrollToPage(selectedIndex, animated: false)
            }
        }
    }

    private func rebuildTabButtons(_ newTitles: [String]) {
        titles = newTitles
        for button in tabButtons { button.removeFromSuperview() }
        tabButtons.removeAll()
        for (index, title) in newTitles.enumerated() {
            let button = UIButton(type: .custom)
            button.tag = index
            button.setTitle(title, for: .normal)
            button.addAction(
                UIAction { [weak self] _ in
                    self?.selectTab(index, scrollPager: true, emitEvent: true)
                }, for: .touchUpInside)
            tabBarScrollView.addSubview(button)
            tabButtons.append(button)
        }
        tabBarScrollView.bringSubviewToFront(indicatorView)
    }

    private func layoutTabBar(barHeight: CGFloat, props: GeneratedTabsProperties) {
        let activeColor = UIColor(templateXHex: props.activeTextColor) ?? UIColor(white: 0.12, alpha: 1)
        let inactiveColor = UIColor(templateXHex: props.inactiveTextColor) ?? UIColor(white: 0.55, alpha: 1)
        indicatorView.backgroundColor = UIColor(templateXHex: props.indicatorColor) ?? .systemRed
        var x: CGFloat = 12
        let spacing: CGFloat = 6
        for (index, button) in tabButtons.enumerated() {
            let isSelected = index == selectedIndex
            button.titleLabel?.font = UIFont.systemFont(
                ofSize: isSelected ? 16 : 15, weight: isSelected ? .bold : .medium)
            button.setTitleColor(isSelected ? activeColor : inactiveColor, for: .normal)
            let textWidth =
                (button.title(for: .normal) as NSString?)?.size(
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
        for (index, page) in pages.enumerated() {
            let target = CGRect(x: CGFloat(index) * width, y: 0, width: width, height: height)
            if page.frame != target { page.frame = target }
        }
        let targetContentSize = CGSize(width: CGFloat(max(1, pages.count)) * width, height: height)
        if pagerScrollView.contentSize != targetContentSize {
            pagerScrollView.contentSize = targetContentSize
        }
        let expectedOffsetX = CGFloat(selectedIndex) * width
        if !isDraggingPage, !pagerScrollView.isDragging, !pagerScrollView.isDecelerating, !isProgrammaticScroll,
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
        updatePageWindows()
        if changed {
            onActiveTabChanged?()
        }
        if emitEvent, clamped != lastReportedIndex {
            lastReportedIndex = clamped
            onChange?(clamped)
        }
    }

    fileprivate func handlePagerScrollDidEnd() {
        isDraggingPage = false
        isProgrammaticScroll = false
        onHorizontalDragChanged?(false)
        let width = pagerScrollView.bounds.width
        if width > 0 {
            let page = Int(round(pagerScrollView.contentOffset.x / width))
            selectTab(page, scrollPager: false, emitEvent: true)
        }
        updatePageWindows()
    }

    fileprivate func handlePagerDidScroll() {
        updatePageWindows()
    }

    fileprivate func handlePagerWillBeginDragging() {
        isDraggingPage = true
        isProgrammaticScroll = false
        onHorizontalDragChanged?(true)
    }

    private func findPrimaryVerticalScrollView(in root: UIView) -> UIScrollView? {
        if let collectionView = root as? UICollectionView { return collectionView }
        if let scrollView = root as? UIScrollView, scrollView !== pagerScrollView, scrollView !== tabBarScrollView {
            return scrollView
        }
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
private final class TabsPagerDelegate: NSObject, UIScrollViewDelegate {
    private weak var owner: TabsComponent?
    init(_ owner: TabsComponent) { self.owner = owner }

    func scrollViewWillBeginDragging(_ scrollView: UIScrollView) {
        owner?.handlePagerWillBeginDragging()
    }

    func scrollViewDidScroll(_ scrollView: UIScrollView) {
        owner?.handlePagerDidScroll()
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

@MainActor
private final class PageScrollView: UIScrollView {
    override func gestureRecognizerShouldBegin(_ gesture: UIGestureRecognizer) -> Bool {
        guard gesture === panGestureRecognizer else { return super.gestureRecognizerShouldBegin(gesture) }
        let velocity = panGestureRecognizer.velocity(in: self)
        guard abs(velocity.x) > abs(velocity.y) else { return false }
        let point = gesture.location(in: self)
        let delta = panGestureRecognizer.translation(in: self)
        var child = hitTest(CGPoint(x: point.x - delta.x, y: point.y - delta.y), with: nil)
        while let current = child, current !== self {
            if let list = current as? UICollectionView,
                (list.collectionViewLayout as? UICollectionViewFlowLayout)?.scrollDirection == .horizontal
            {
                return false
            }
            child = current.superview
        }
        return super.gestureRecognizerShouldBegin(gesture)
    }
}
