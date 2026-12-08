import UIKit

@MainActor
protocol TXWaterfallLayoutDelegate: AnyObject {
    func waterfallSpanCount(in layout: TXWaterfallLayout) -> Int
    func waterfallIsFullSpan(in layout: TXWaterfallLayout, at indexPath: IndexPath) -> Bool
    func waterfallHeight(in layout: TXWaterfallLayout, at indexPath: IndexPath, columnWidth: CGFloat) -> CGFloat
}

@MainActor
final class TXWaterfallLayout: UICollectionViewLayout {
    weak var delegate: TXWaterfallLayoutDelegate?
    var sectionInset: UIEdgeInsets = .zero
    var minimumLineSpacing: CGFloat = 0
    var minimumInteritemSpacing: CGFloat = 0

    private var attributes: [UICollectionViewLayoutAttributes] = []
    private var contentSize: CGSize = .zero
    private var preparedWidth: CGFloat = 0

    override var collectionViewContentSize: CGSize { contentSize }

    override func prepare() {
        super.prepare()
        attributes.removeAll(keepingCapacity: true)
        guard let collectionView, collectionView.numberOfSections > 0 else {
            contentSize = .zero
            return
        }
        let width = collectionView.bounds.width
        preparedWidth = width
        guard width > 0 else {
            contentSize = .zero
            return
        }
        let itemCount = collectionView.numberOfItems(inSection: 0)
        guard itemCount > 0 else {
            contentSize = CGSize(width: width, height: sectionInset.top + sectionInset.bottom)
            return
        }
        let spanCount = max(1, delegate?.waterfallSpanCount(in: self) ?? 2)
        let innerWidth = max(1, width - sectionInset.left - sectionInset.right)
        let columnWidth = max(1, (innerWidth - minimumInteritemSpacing * CGFloat(spanCount - 1)) / CGFloat(spanCount))
        var columnHeights = Array(repeating: sectionInset.top, count: spanCount)
        var hasPlacedItem = Array(repeating: false, count: spanCount)

        for item in 0..<itemCount {
            let path = IndexPath(item: item, section: 0)
            let isFullSpan = spanCount == 1 || (delegate?.waterfallIsFullSpan(in: self, at: path) ?? false)
            let attr = UICollectionViewLayoutAttributes(forCellWith: path)
            if isFullSpan {
                let maxY = columnHeights.max() ?? sectionInset.top
                let hasAny = hasPlacedItem.contains(true)
                let y = hasAny ? maxY + minimumLineSpacing : maxY
                let height = max(1, delegate?.waterfallHeight(in: self, at: path, columnWidth: innerWidth) ?? 44)
                attr.frame = CGRect(x: sectionInset.left, y: y, width: innerWidth, height: height)
                let nextY = y + height
                for col in 0..<spanCount {
                    columnHeights[col] = nextY
                    hasPlacedItem[col] = true
                }
            } else {
                var targetCol = 0
                var minY = columnHeights[0]
                for col in 1..<spanCount where columnHeights[col] < minY {
                    minY = columnHeights[col]
                    targetCol = col
                }
                let y = hasPlacedItem[targetCol] ? minY + minimumLineSpacing : minY
                let x = sectionInset.left + CGFloat(targetCol) * (columnWidth + minimumInteritemSpacing)
                let height = max(1, delegate?.waterfallHeight(in: self, at: path, columnWidth: columnWidth) ?? 44)
                attr.frame = CGRect(x: x, y: y, width: columnWidth, height: height)
                columnHeights[targetCol] = y + height
                hasPlacedItem[targetCol] = true
            }
            attributes.append(attr)
        }
        let maxHeight = (columnHeights.max() ?? sectionInset.top) + sectionInset.bottom
        contentSize = CGSize(width: width, height: maxHeight)
    }

    override func layoutAttributesForElements(in rect: CGRect) -> [UICollectionViewLayoutAttributes]? {
        attributes.filter { $0.frame.intersects(rect) }
    }

    override func layoutAttributesForItem(at indexPath: IndexPath) -> UICollectionViewLayoutAttributes? {
        guard indexPath.section == 0, attributes.indices.contains(indexPath.item) else { return nil }
        return attributes[indexPath.item]
    }

    override func shouldInvalidateLayout(forBoundsChange newBounds: CGRect) -> Bool {
        abs(newBounds.width - preparedWidth) > 0.5
    }
}
