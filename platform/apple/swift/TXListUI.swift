import UIKit

@MainActor
final class TXListUI: TXPlatformUI {
    var isVirtual: Bool { node.virtualList }
    var isHorizontal: Bool { node.typed.listProperties.orientation == "horizontal" }
    var cellView: ((String) throws -> UIView)?
    var cellSize: ((String) -> CGSize)?
    var requestWindow: ((String, Int, Int) -> Void)?
    var itemCount: Int { node.listItems.isEmpty ? node.children.count : node.listItems.count }
    func id(at index: Int) -> String {
        node.listItems.isEmpty ? node.children[index] : node.listItems[index].id
    }
    func type(at index: Int) -> String { node.listItems.indices.contains(index) ? node.listItems[index].type : "cell" }
    private lazy var coordinator = TXListCoordinator(self)
    private var previousItems: [TXListItem] = []
    private var availableChildren = Set<String>()
    private var previousOrientation = "vertical"

    fileprivate lazy var collectionView: UICollectionView = {
        let layout = UICollectionViewFlowLayout()
        layout.scrollDirection = .vertical
        layout.minimumLineSpacing = 0
        layout.minimumInteritemSpacing = 0
        let view = UICollectionView(frame: .zero, collectionViewLayout: layout)
        view.backgroundColor = .clear
        view.showsVerticalScrollIndicator = true
        view.dataSource = coordinator
        view.delegate = coordinator
        view.prefetchDataSource = coordinator
        return view
    }()

    override func makeView(imageLoader: TXImageLoader, components: TXNativeComponentRegistry) throws -> UIView {
        isVirtual ? collectionView : TXView()
    }

    override func updateComponent(components: TXNativeComponentRegistry) {
        guard isVirtual, view != nil else { return }
        let layout = collectionView.collectionViewLayout as! UICollectionViewFlowLayout
        let direction: UICollectionView.ScrollDirection = isHorizontal ? .horizontal : .vertical
        let metadataChanged =
            previousItems != node.listItems || previousOrientation != node.typed.listProperties.orientation
        if layout.scrollDirection != direction { layout.scrollDirection = direction }
        let currentChildren = Set(node.children)
        let newlyAvailable = currentChildren.subtracting(availableChildren)
        previousItems = node.listItems
        previousOrientation = node.typed.listProperties.orientation
        availableChildren = currentChildren
        coordinator.preloaded = coordinator.preloaded.intersection(node.children)
        if node.children.isEmpty { coordinator.resetWindow() }
        if metadataChanged { collectionView.reloadData() } else { coordinator.refreshVisibleCells(newlyAvailable) }
        coordinator.requestInitialWindow()
        coordinator.materializePrefetched()
    }

    override func release() {
        if isVirtual {
            collectionView.dataSource = nil
            collectionView.delegate = nil
            collectionView.prefetchDataSource = nil
        }
        coordinator.preloaded.removeAll()
        super.release()
    }
}

private final class TXListCell: UICollectionViewCell {
    var boundID: String?
}

@MainActor
private final class TXListCoordinator: NSObject, UICollectionViewDataSource, UICollectionViewDelegateFlowLayout,
    UICollectionViewDataSourcePrefetching
{
    private weak var owner: TXListUI?
    private var registered = Set<String>()
    var preloaded = Set<String>()
    private let preloadLimit = 4

    init(_ owner: TXListUI) { self.owner = owner }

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
            collectionView.register(TXListCell.self, forCellWithReuseIdentifier: reuseID)
        }
        let cell = collectionView.dequeueReusableCell(withReuseIdentifier: reuseID, for: indexPath) as! TXListCell
        bind(cell, id: id)
        preloaded.remove(id)
        return cell
    }

    private func bind(_ cell: TXListCell, id: String) {
        guard let owner else { return }
        if cell.boundID == id, !cell.contentView.subviews.isEmpty { return }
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
            if owner.node.children.contains(id), let cell = owner.collectionView.cellForItem(at: path) as? TXListCell,
                available.contains(id) || cell.contentView.subviews.isEmpty
            {
                bind(cell, id: id)
            }
        }
    }

    func collectionView(
        _ collectionView: UICollectionView, layout collectionViewLayout: UICollectionViewLayout,
        sizeForItemAt indexPath: IndexPath
    ) -> CGSize {
        guard let owner else { return .zero }
        let id = owner.id(at: indexPath.item)
        let measured = owner.cellSize?(id) ?? .zero
        let estimate =
            owner.node.listItems.indices.contains(indexPath.item) ? owner.node.listItems[indexPath.item] : nil
        if owner.isHorizontal {
            return CGSize(
                width: max(1, measured.width > 0 ? measured.width : estimate?.estimatedWidth ?? 44),
                height: max(1, measured.height > 0 ? measured.height : estimate?.estimatedHeight ?? 44))
        }
        return CGSize(
            width: collectionView.bounds.width,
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
        _ collectionView: UICollectionView, didEndDisplaying cell: UICollectionViewCell,
        forItemAt indexPath: IndexPath
    ) {
        guard let cell = cell as? TXListCell else { return }
        cell.boundID = nil
        for child in cell.contentView.subviews { child.removeFromSuperview() }
    }

    func materializePrefetched() {
        for id in preloaded { schedulePreload(id) }
    }

    private func schedulePreload(_ id: String) {
        DispatchQueue.main.async { [weak self] in
            guard let self, self.preloaded.contains(id), let owner = self.owner,
                owner.node.children.contains(id)
            else { return }
            _ = try? owner.cellView?(id)
        }
    }

    private var requestedWindow: Int?
    private var lastOffset: CGFloat?
    func resetWindow() {
        requestedWindow = nil
        lastOffset = nil
    }
    func requestInitialWindow() {
        if !ownerItemsEmpty, requestedWindow == nil { requestWindow(start: 0) }
    }
    private var ownerItemsEmpty: Bool { owner?.itemCount == 0 }
    func scrollViewDidScroll(_ scrollView: UIScrollView) {
        guard let owner else { return }
        let offset = owner.isHorizontal ? scrollView.contentOffset.x : scrollView.contentOffset.y
        let direction = offset - (lastOffset ?? offset)
        lastOffset = offset
        let visible = owner.collectionView.indexPathsForVisibleItems.map(\.item).sorted()
        guard let first = visible.first, let last = visible.last else { return }
        if let requestedWindow {
            let movement =
                direction != 0 ? direction : first >= requestedWindow + 8 ? 1 : last < requestedWindow + 8 ? -1 : 0
            if movement < 0, first < requestedWindow + 3, requestedWindow > 0 {
                requestWindow(start: max(0, last - 15, min((first / 8) * 8, requestedWindow - 8)))
            } else if movement > 0, last >= requestedWindow + 12, requestedWindow + 16 < owner.itemCount {
                requestWindow(start: min(first, max((first / 8) * 8, requestedWindow + 8)))
            }
        } else {
            requestWindow(start: (first / 8) * 8)
        }
    }
    private func requestWindow(start: Int) {
        guard let owner, owner.isVirtual, requestedWindow != start else { return }
        requestedWindow = start
        owner.requestWindow?(owner.node.id, start, 16)
    }
}
