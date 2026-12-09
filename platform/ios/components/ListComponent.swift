import UIKit

@MainActor
final class ListComponent: Component {
    var isVirtual: Bool { node.virtualList }
    var isHorizontal: Bool { node.typed.listProperties.orientation == .horizontal }
    var spanCount: Int { max(1, Int(node.typed.listProperties.spanCount)) }
    var isWaterfall: Bool { !isHorizontal && spanCount > 1 }
    var cellView: ((String) throws -> UIView)?
    var cellSize: ((String) -> CGSize)?
    var requestWindow: ((String, Int, Int) -> Void)?
    var visibleWindowMiss: ((Bool) -> Void)?
    var onNestedScroll: ((UIScrollView) -> Void)?
    var scrollViewForNested: UIScrollView { collectionView }
    fileprivate private(set) var windowActive = true
    func setWindowActive(_ active: Bool) {
        guard windowActive != active else { return }
        windowActive = active
        coordinator.cancelPreload()
        coordinator.resetWindow()
        guard isVirtual, view != nil else { return }
        if active {
            coordinator.updateVisibleWindow()
            coordinator.requestInitialWindow()
        } else {
            visibleWindowMiss?(false)
            requestWindow?(node.id, 0, 0)
        }
    }
    var itemCount: Int { isVirtual ? displayedItems.count : node.children.count }
    func id(at index: Int) -> String {
        isVirtual ? displayedItems[index].id : node.children[index]
    }

    func type(at index: Int) -> String { displayedItems.indices.contains(index) ? displayedItems[index].type : "cell" }
    private lazy var coordinator = ListCoordinator(self)
    fileprivate var displayedItems: [ListItem] = []
    fileprivate var availableChildren = Set<String>()
    private var previousOrientation: Orientation = .vertical
    private var previousSpanCount = 1
    private var previousCrossSize: CGFloat = 0

    private lazy var flowLayout: UICollectionViewFlowLayout = {
        let layout = UICollectionViewFlowLayout()
        layout.scrollDirection = .vertical
        layout.minimumLineSpacing = 0
        layout.minimumInteritemSpacing = 0
        return layout
    }()

    private lazy var waterfallLayout: WaterfallLayout = {
        let layout = WaterfallLayout()
        layout.delegate = coordinator
        return layout
    }()

    fileprivate lazy var collectionView: UICollectionView = {
        let view = UICollectionView(frame: .zero, collectionViewLayout: flowLayout)
        view.backgroundColor = .clear
        view.contentInsetAdjustmentBehavior = .never
        view.showsVerticalScrollIndicator = true
        view.dataSource = coordinator
        view.delegate = coordinator
        view.prefetchDataSource = coordinator
        return view
    }()

    override func makeView(imageLoader: TemplateImageLoader, components: TemplateComponentRegistry) throws -> UIView {
        isVirtual ? collectionView : ContainerView()
    }

    override func updateComponent(components: TemplateComponentRegistry) {
        guard isVirtual, view != nil else { return }
        coordinator.isApplying = true
        configureCollectionLayout()

        let orientationChanged = previousOrientation != node.typed.listProperties.orientation
        let spanChanged = previousSpanCount != spanCount
        let crossSize = isHorizontal ? node.frame.height : node.frame.width
        if orientationChanged || spanChanged || previousCrossSize != crossSize { coordinator.clearSizes() }
        previousCrossSize = crossSize

        let metadataChanged = displayedItems != node.listItems || orientationChanged || spanChanged
        let reset =
            displayedItems.isEmpty || (windowActive && node.children.isEmpty) || orientationChanged || spanChanged
        if reset {
            coordinator.resetWindow()
            coordinator.clearSizes()
        }
        if metadataChanged { coordinator.updateMetadata() }
        let sizesChanged = coordinator.updateSizes()
        let anchor = reset || (!metadataChanged && !sizesChanged) ? nil : coordinator.captureAnchor(displayedItems)

        let currentChildren = Set(node.children)
        let newlyAvailable = currentChildren.subtracting(availableChildren)
        previousOrientation = node.typed.listProperties.orientation
        previousSpanCount = spanCount
        availableChildren = currentChildren
        coordinator.preloaded = coordinator.preloaded.intersection(node.children)
        if node.children.isEmpty { coordinator.resetWindow() }

        if metadataChanged { applyItemUpdates(reset: reset) }
        reconcileScrollPosition(
            reset: reset, metadataChanged: metadataChanged, sizesChanged: sizesChanged, anchor: anchor)
        coordinator.refreshVisibleCells(newlyAvailable)

        coordinator.isApplying = false
        let initialWindow = metadataChanged && (reset || anchor == nil) && currentChildren.count == newlyAvailable.count
        syncListWindow(adoptInitial: initialWindow)
    }

    private func configureCollectionLayout() {
        let enabled = node.typed.listProperties.scrollBarEnable
        collectionView.showsHorizontalScrollIndicator = enabled && isHorizontal
        collectionView.showsVerticalScrollIndicator = enabled && !isHorizontal
        let padding = CGFloat(node.typed.padding)
        let borderInsets = border.contentInsets(style: node.typed)
        let insets = UIEdgeInsets(
            top: padding + borderInsets.top, left: padding + borderInsets.left,
            bottom: padding + borderInsets.bottom, right: padding + borderInsets.right)
        let gap = CGFloat(node.typed.gap)
        let targetLayout: UICollectionViewLayout = isWaterfall ? waterfallLayout : flowLayout
        if collectionView.collectionViewLayout !== targetLayout {
            collectionView.setCollectionViewLayout(targetLayout, animated: false)
        }
        if isWaterfall {
            waterfallLayout.sectionInset = insets
            waterfallLayout.minimumLineSpacing = gap
            waterfallLayout.minimumInteritemSpacing = gap
        } else {
            flowLayout.sectionInset = insets
            flowLayout.minimumLineSpacing = gap
            flowLayout.minimumInteritemSpacing = gap
            let direction: UICollectionView.ScrollDirection = isHorizontal ? .horizontal : .vertical
            if flowLayout.scrollDirection != direction { flowLayout.scrollDirection = direction }
        }
    }

    private func applyItemUpdates(reset: Bool) {
        coordinator.resetWindow()
        let nextItems = node.listItems
        if !reset, !displayedItems.isEmpty,
            collectionView.numberOfItems(inSection: 0) == displayedItems.count,
            let range = insertedRange(in: nextItems)
        {
            let paths = range.map { IndexPath(item: $0, section: 0) }
            UIView.performWithoutAnimation {
                collectionView.performBatchUpdates {
                    self.displayedItems = nextItems
                    self.collectionView.insertItems(at: paths)
                }
            }
        } else {
            displayedItems = nextItems
            collectionView.reloadData()
        }
    }

    private func reconcileScrollPosition(
        reset: Bool, metadataChanged: Bool, sizesChanged: Bool, anchor: ListCoordinator.Anchor?
    ) {
        if sizesChanged { collectionView.collectionViewLayout.invalidateLayout() }
        collectionView.layoutIfNeeded()
        // Reloading or changing flow direction can adjust the viewport during layout.
        if reset {
            collectionView.setContentOffset(.zero, animated: false)
        } else if metadataChanged || sizesChanged {
            coordinator.restoreAnchor(anchor)
        }
        collectionView.layoutIfNeeded()
    }

    private func syncListWindow(adoptInitial: Bool) {
        if adoptInitial { coordinator.adoptInitialWindow() }
        coordinator.updateVisibleWindow()
        coordinator.requestInitialWindow()
        coordinator.materializePrefetched()
    }

    // A contiguous insertion leaves the other keys, reuse types and estimates intact.
    private func insertedRange(in incoming: [ListItem]) -> Range<Int>? {
        let added = incoming.count - displayedItems.count
        guard added > 0 else { return nil }
        let first = displayedItems.indices.first { displayedItems[$0] != incoming[$0] } ?? displayedItems.count
        guard displayedItems[first...].elementsEqual(incoming[(first + added)...]) else { return nil }
        return first..<(first + added)
    }

    override func release() {
        if isVirtual {
            collectionView.dataSource = nil
            collectionView.delegate = nil
            collectionView.prefetchDataSource = nil
        }
        coordinator.preloaded.removeAll()
        coordinator.clearSizes()
        visibleWindowMiss?(false)
        coordinator.cancelPreload()
        super.release()
    }
}

private final class ListCell: UICollectionViewCell {
    var boundID: String?
}

@MainActor
private final class ListCoordinator: NSObject, UICollectionViewDataSource, UICollectionViewDelegateFlowLayout,
    UICollectionViewDataSourcePrefetching, WaterfallLayoutDelegate
{
    private weak var owner: ListComponent?
    var isApplying = false
    private var registered = Set<String>()
    var preloaded = Set<String>()
    private let preloadLimit = 4
    private var measuredSizes: [String: CGSize] = [:]
    private var estimatedSizes: [String: CGSize] = [:]
    private var itemPositions: [String: Int] = [:]
    struct Anchor {
        let id: String
        let distance: CGFloat
        let index: Int
    }

    func clearSizes() { measuredSizes.removeAll() }
    func updateMetadata() {
        guard let owner else { return }
        estimatedSizes = Dictionary(
            uniqueKeysWithValues: owner.node.listItems.map {
                ($0.id, CGSize(width: $0.estimatedWidth, height: $0.estimatedHeight))
            })
        itemPositions = Dictionary(
            uniqueKeysWithValues: owner.node.listItems.enumerated().map { ($0.element.id, $0.offset) })
        measuredSizes = measuredSizes.filter { estimatedSizes[$0.key] != nil }
    }

    func updateSizes() -> Bool {
        guard let owner else { return false }
        var changed = false
        for id in owner.node.children {
            let size = owner.cellSize?(id) ?? .zero
            if size.width > 0, size.height > 0, measuredSizes[id] != size {
                let previous = measuredSizes[id] ?? estimatedSizes[id] ?? CGSize(width: 44, height: 44)
                if owner.isHorizontal ? previous.width != size.width : previous.height != size.height {
                    changed = true
                }
                measuredSizes[id] = size
            }
        }
        return changed
    }

    func captureAnchor(_ previous: [ListItem]) -> Anchor? {
        guard let owner else { return nil }
        let offset = owner.isHorizontal ? owner.collectionView.contentOffset.x : owner.collectionView.contentOffset.y
        for path in owner.collectionView.indexPathsForVisibleItems.sorted(by: { $0.item < $1.item }) {
            guard previous.indices.contains(path.item), estimatedSizes[previous[path.item].id] != nil,
                let frame = owner.collectionView.layoutAttributesForItem(at: path)?.frame
            else { continue }
            return Anchor(
                id: previous[path.item].id, distance: (owner.isHorizontal ? frame.minX : frame.minY) - offset,
                index: path.item)
        }
        if let path = owner.collectionView.indexPathsForVisibleItems.min(by: { $0.item < $1.item }),
            previous.indices.contains(path.item),
            let frame = owner.collectionView.layoutAttributesForItem(at: path)?.frame
        {
            return Anchor(
                id: previous[path.item].id, distance: (owner.isHorizontal ? frame.minX : frame.minY) - offset,
                index: path.item)
        }
        return nil
    }

    func restoreAnchor(_ anchor: Anchor?) {
        guard let owner, let anchor, !owner.node.listItems.isEmpty else { return }
        let index =
            itemPositions[anchor.id]
            ?? min(anchor.index, owner.node.listItems.count - 1)
        guard
            let frame = owner.collectionView.layoutAttributesForItem(at: IndexPath(item: index, section: 0))?.frame
        else { return }
        var offset = owner.collectionView.contentOffset
        if owner.isHorizontal {
            offset.x = max(0, frame.minX - anchor.distance)
        } else {
            offset.y = max(0, frame.minY - anchor.distance)
        }
        if abs(offset.x - owner.collectionView.contentOffset.x) > 0.5
            || abs(offset.y - owner.collectionView.contentOffset.y) > 0.5
        {
            owner.collectionView.setContentOffset(offset, animated: false)
        }
    }

    func updateVisibleWindow() {
        guard let owner else { return }
        scrollViewDidScroll(owner.collectionView)
    }

    init(_ owner: ListComponent) { self.owner = owner }

    func numberOfSections(in collectionView: UICollectionView) -> Int { 1 }

    func collectionView(_ collectionView: UICollectionView, numberOfItemsInSection section: Int) -> Int {
        owner?.itemCount ?? 0
    }

    func collectionView(_ collectionView: UICollectionView, cellForItemAt indexPath: IndexPath) -> UICollectionViewCell
    {
        guard let owner else { return UICollectionViewCell() }
        let id = owner.id(at: indexPath.item)
        let type = owner.type(at: indexPath.item)
        let reuseID = "templatex.cell.\(type)"
        if registered.insert(reuseID).inserted {
            collectionView.register(ListCell.self, forCellWithReuseIdentifier: reuseID)
        }
        let cell = collectionView.dequeueReusableCell(withReuseIdentifier: reuseID, for: indexPath) as! ListCell
        bind(cell, id: id)
        preloaded.remove(id)
        return cell
    }

    private func bind(_ cell: ListCell, id: String) {
        guard let owner else { return }
        if cell.boundID == id, let content = cell.contentView.subviews.first {
            content.frame = CGRect(origin: .zero, size: owner.cellSize?(id) ?? .zero)
            return
        }
        cell.boundID = id
        for child in cell.contentView.subviews { child.removeFromSuperview() }
        if let content = try? owner.cellView?(id) {
            content.frame = CGRect(origin: .zero, size: owner.cellSize?(id) ?? .zero)
            cell.contentView.addSubview(content)
        }
    }

    func refreshVisibleCells(_ available: Set<String>) {
        guard let owner else { return }
        for path in owner.collectionView.indexPathsForVisibleItems where path.item < owner.itemCount {
            let id = owner.id(at: path.item)
            if owner.node.children.contains(id), let cell = owner.collectionView.cellForItem(at: path) as? ListCell,
                available.contains(id) || cell.contentView.subviews.isEmpty || cell.boundID == id
            {
                bind(cell, id: id)
            }
        }
    }

    func waterfallSpanCount(in layout: WaterfallLayout) -> Int {
        owner?.spanCount ?? 1
    }

    func waterfallIsFullSpan(in layout: WaterfallLayout, at indexPath: IndexPath) -> Bool {
        guard let owner, owner.displayedItems.indices.contains(indexPath.item) else { return false }
        return owner.displayedItems[indexPath.item].fullSpan
    }

    func waterfallHeight(in layout: WaterfallLayout, at indexPath: IndexPath, columnWidth: CGFloat) -> CGFloat {
        guard let owner else { return 44 }
        let id = owner.id(at: indexPath.item)
        let measured = measuredSizes[id] ?? owner.cellSize?(id) ?? .zero
        let estimate =
            owner.displayedItems.indices.contains(indexPath.item) ? owner.displayedItems[indexPath.item] : nil
        return max(1, measured.height > 0 ? measured.height : estimate?.estimatedHeight ?? 44)
    }

    func collectionView(
        _ collectionView: UICollectionView, layout collectionViewLayout: UICollectionViewLayout,
        sizeForItemAt indexPath: IndexPath
    ) -> CGSize {
        guard let owner else { return .zero }
        let id = owner.id(at: indexPath.item)
        let measured = measuredSizes[id] ?? owner.cellSize?(id) ?? .zero
        let estimate =
            owner.displayedItems.indices.contains(indexPath.item) ? owner.displayedItems[indexPath.item] : nil
        if owner.isHorizontal {
            return CGSize(
                width: max(1, measured.width > 0 ? measured.width : estimate?.estimatedWidth ?? 44),
                height: max(
                    1,
                    collectionView.bounds.height
                        - ((collectionViewLayout as? UICollectionViewFlowLayout)?.sectionInset.top ?? 0)
                        - ((collectionViewLayout as? UICollectionViewFlowLayout)?.sectionInset.bottom ?? 0)))
        }
        return CGSize(
            width: max(
                1,
                collectionView.bounds.width
                    - ((collectionViewLayout as? UICollectionViewFlowLayout)?.sectionInset.left ?? 0)
                    - ((collectionViewLayout as? UICollectionViewFlowLayout)?.sectionInset.right ?? 0)),
            height: max(1, measured.height > 0 ? measured.height : estimate?.estimatedHeight ?? 44))
    }

    func collectionView(_ collectionView: UICollectionView, prefetchItemsAt indexPaths: [IndexPath]) {
        guard let owner else { return }
        for path in indexPaths where preloaded.count < preloadLimit {
            guard path.item < owner.itemCount else { continue }
            let id = owner.id(at: path.item)
            guard owner.node.children.contains(id) else { continue }
            if preloaded.insert(id).inserted { schedulePreload(id) }
        }
    }

    func collectionView(_ collectionView: UICollectionView, cancelPrefetchingForItemsAt indexPaths: [IndexPath]) {
        guard let owner else { return }
        for path in indexPaths where path.item < owner.itemCount {
            let id = owner.id(at: path.item)
            preloaded.remove(id)
        }
    }

    func collectionView(
        _ collectionView: UICollectionView, willDisplay cell: UICollectionViewCell,
        forItemAt indexPath: IndexPath
    ) {
        guard let owner, indexPath.item < owner.itemCount, let cell = cell as? ListCell else { return }
        let id = owner.id(at: indexPath.item)
        // UIKit can prepare a placeholder before Core delivers its window,
        // then display it without calling cellForItem again.
        bind(cell, id: id)
        preloaded.remove(id)
    }

    func collectionView(
        _ collectionView: UICollectionView, didEndDisplaying cell: UICollectionViewCell,
        forItemAt indexPath: IndexPath
    ) {
        guard let owner, indexPath.item < owner.itemCount, let cell = cell as? ListCell,
            cell.boundID == owner.id(at: indexPath.item)
        else { return }
        cell.boundID = nil
        for child in cell.contentView.subviews { child.removeFromSuperview() }
    }

    func materializePrefetched() {
        for id in preloaded { schedulePreload(id) }
    }

    private var pendingWindow: (Int, Int)?
    private var preloadQueue = Set<String>()
    private var displayLink: CADisplayLink?
    func cancelPreload() {
        displayLink?.invalidate()
        displayLink = nil
        preloadQueue.removeAll()
        pendingWindow = nil
    }

    private func schedulePreload(_ id: String) {
        preloadQueue.insert(id)
        ensureDisplayLink()
    }

    private func ensureDisplayLink() {
        if displayLink == nil {
            let link = CADisplayLink(target: self, selector: #selector(preloadFrame))
            link.add(to: .main, forMode: .common)
            displayLink = link
        }
    }
    @objc private func preloadFrame() {
        if let pendingWindow {
            self.pendingWindow = nil
            requestWindow(start: pendingWindow.0, count: pendingWindow.1)
        }
        let deadline = CACurrentMediaTime() + 0.002
        while let id = preloadQueue.first {
            preloadQueue.remove(id)
            if let owner, preloaded.contains(id), owner.node.children.contains(id) {
                _ = try? owner.cellView?(id)
            }
            if CACurrentMediaTime() >= deadline { break }
        }
        if preloadQueue.isEmpty { cancelPreload() }
    }

    private var requestedWindow: Int?
    private var lastOffset: CGFloat?
    func resetWindow() {
        pendingWindow = nil
        requestedWindow = nil
        lastOffset = nil
    }

    func adoptInitialWindow() {
        guard requestedWindow == nil, let owner else { return }
        let children = owner.node.children
        guard !children.isEmpty, children.count <= owner.itemCount,
            children.indices.allSatisfy({ children[$0] == owner.id(at: $0) })
        else { return }
        requestedWindow = 0
        requestedCount = children.count
    }

    func requestInitialWindow() {
        if let owner, owner.windowActive, owner.itemCount > 0, requestedWindow == nil {
            requestWindow(start: 0, count: min(5, owner.itemCount))
        }
    }

    func scrollViewDidScroll(_ scrollView: UIScrollView) {
        guard !isApplying, let owner, owner.windowActive else { return }
        owner.onNestedScroll?(scrollView)
        let offset = owner.isHorizontal ? scrollView.contentOffset.x : scrollView.contentOffset.y
        let direction = offset - (lastOffset ?? offset)
        lastOffset = offset
        guard owner.isVirtual else { return }
        updateWindow(in: scrollView.bounds, direction: direction, owner: owner)
    }

    private func updateWindow(in bounds: CGRect, direction: CGFloat, owner: ListComponent) {
        // During a programmatic jump the visible cell wrappers can still describe
        // the previous viewport. Query layout attributes at the new bounds.
        let visible =
            (owner.collectionView.collectionViewLayout.layoutAttributesForElements(in: bounds) ?? [])
            .filter { $0.representedElementCategory == .cell && $0.indexPath.item < owner.itemCount }
            .map { $0.indexPath.item }.sorted()
        let missing = visible.contains { !owner.availableChildren.contains(owner.id(at: $0)) }
        owner.visibleWindowMiss?(missing)
        guard let first = visible.first, let last = visible.last else { return }

        let window = bufferedWindow(first: first, last: last, itemCount: owner.itemCount)
        let count = window.count
        if !missing, requestedCount <= count, direction == 0, let requestedWindow, first >= requestedWindow,
            last < requestedWindow + requestedCount
        {
            return
        }
        let movement = direction != 0 ? direction : 1
        if !missing, requestedCount <= count, let requestedWindow, first >= requestedWindow + (movement < 0 ? 1 : 0),
            last < requestedWindow + requestedCount - (movement > 0 ? 1 : 0)
        {
            pendingWindow = nil
            return
        }

        let start = window.lowerBound
        if !missing, let requestedWindow, first >= requestedWindow, last < requestedWindow + requestedCount {
            pendingWindow = (start, count)
            ensureDisplayLink()
        } else {
            pendingWindow = nil
            requestWindow(start: start, count: count)
        }
        preloadAdjacent(first: first, last: last, movement: movement, owner: owner)
    }

    private func bufferedWindow(first: Int, last: Int, itemCount: Int) -> Range<Int> {
        let visibleCount = last - first + 1
        let count = min(itemCount, 32, visibleCount + 4)
        let leadingBuffer = min(2, max(0, count - visibleCount))
        let start = min(itemCount - count, max(0, first - leadingBuffer))
        return start..<(start + count)
    }

    private func preloadAdjacent(first: Int, last: Int, movement: CGFloat, owner: ListComponent) {
        let adjacent =
            movement > 0
            ? Array((last + 1)..<min(owner.itemCount, last + 5))
            : Array(max(0, first - 4)..<first)
        for index in adjacent {
            let id = owner.id(at: index)
            if owner.node.children.contains(id), preloaded.count < preloadLimit { preloaded.insert(id) }
        }
        materializePrefetched()
    }
    private var requestedCount = 0

    private func requestWindow(start: Int, count: Int) {
        guard let owner, owner.windowActive, owner.isVirtual, requestedWindow != start || requestedCount != count else {
            return
        }
        requestedWindow = start
        requestedCount = count
        owner.requestWindow?(owner.node.id, start, count)
    }
}
