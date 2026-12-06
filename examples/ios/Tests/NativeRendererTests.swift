@_spi(Testing) import TemplateX
import UIKit
import XCTest

@MainActor
private final class RendererImageLoader: TXImageLoader {
    final class Request: TXImageLoadTask {
        var cancelled = false
        func cancel() { cancelled = true }
    }
    var requests: [Request] = []
    var completions: [@MainActor (UIImage?) -> Void] = []
    func load(_ url: String, completion: @escaping @MainActor (UIImage?) -> Void) -> TXImageLoadTask? {
        let request = Request()
        requests.append(request)
        completions.append(completion)
        return request
    }
}

final class NativeRendererTests: XCTestCase {
    @MainActor
    func testNativeControlsChangeAndFinish() async throws {
        let engine = TXTemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 390, height: 240))
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        var ready: XCTestExpectation? = expectation(description: "load controls")
        engine.onError = { XCTFail($0) }
        engine.onBatch = { ops in
            try renderer.apply(ops)
            ready?.fulfill()
            ready = nil
        }
        let url = try XCTUnwrap(Bundle.main.url(forResource: "controls", withExtension: "json"))
        engine.load(try String(contentsOf: url, encoding: .utf8), width: 390)
        await fulfillment(of: [try XCTUnwrap(ready)], timeout: 5)
        let slider = try XCTUnwrap(renderer.view(for: "level") as? UISlider)
        let toggle = try XCTUnwrap(renderer.view(for: "toggle") as? UISwitch)
        XCTAssertEqual(renderer.view(for: "rule")?.frame.height, 2)
        XCTAssertFalse(slider.isEnabled)
        ready = expectation(description: "enable")
        toggle.setOn(true, animated: false)
        toggle.sendActions(for: .valueChanged)
        await fulfillment(of: [try XCTUnwrap(ready)], timeout: 5)
        XCTAssertTrue(slider.isEnabled)
        ready = expectation(description: "change")
        slider.value = 0.61
        slider.sendActions(for: .valueChanged)
        await fulfillment(of: [try XCTUnwrap(ready)], timeout: 5)
        XCTAssertEqual(slider.value, 0.5)
        ready = expectation(description: "finish")
        slider.sendActions(for: .touchUpOutside)
        await fulfillment(of: [try XCTUnwrap(ready)], timeout: 5)
        XCTAssertEqual(renderer.resolvedNode("result")?.text, "Finished: 0.5")
    }

    @MainActor
    func testCheckBoxControlledChangeAndShapes() async throws {
        let engine = TXTemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 390, height: 1000))
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        let source = try String(
            contentsOf: XCTUnwrap(Bundle.main.url(forResource: "check-box", withExtension: "json")), encoding: .utf8)
        var ready: XCTestExpectation? = expectation(description: "load")
        engine.onError = { XCTFail($0) }
        engine.onBatch = { ops in
            try renderer.apply(ops)
            ready?.fulfill()
            ready = nil
        }
        engine.load(source, width: 390)
        await fulfillment(of: [try XCTUnwrap(ready)], timeout: 5)
        let circle = try XCTUnwrap(renderer.view(for: "circle") as? UIControl)
        let square = try XCTUnwrap(renderer.view(for: "square") as? UIControl)
        XCTAssertEqual(circle.accessibilityValue, "未选中")
        XCTAssertEqual(square.accessibilityValue, "已选中")
        circle.layoutIfNeeded()
        square.layoutIfNeeded()
        XCTAssertTrue(circle.layer.sublayers?.contains { $0 is CAShapeLayer } == true)
        ready = expectation(description: "change")
        circle.sendActions(for: .touchUpInside)
        await fulfillment(of: [try XCTUnwrap(ready)], timeout: 5)
        XCTAssertEqual(circle.accessibilityValue, "已选中")
        XCTAssertEqual(renderer.resolvedNode("circle-state")?.text, "圆形已选中")
        XCTAssertEqual(renderer.resolvedNode("count")?.text, "变更事件：1")
        ready = expectation(description: "external")
        engine.updateData(#"{"circle":false,"square":false}"#)
        await fulfillment(of: [try XCTUnwrap(ready)], timeout: 5)
        XCTAssertEqual(circle.accessibilityValue, "未选中")
        XCTAssertEqual(renderer.resolvedNode("count")?.text, "变更事件：1")
        let half = try XCTUnwrap(renderer.view(for: "half-circle") as? UIControl)
        XCTAssertEqual(half.accessibilityValue, "半选")
        ready = expectation(description: "half to checked")
        half.sendActions(for: .touchUpInside)
        await fulfillment(of: [try XCTUnwrap(ready)], timeout: 5)
        XCTAssertEqual(half.accessibilityValue, "已选中")
        XCTAssertEqual(renderer.resolvedNode("count")?.text, "变更事件：2")
        ready = expectation(description: "disabled")
        engine.updateData(#"{"disabled":true}"#)
        await fulfillment(of: [try XCTUnwrap(ready)], timeout: 5)
        XCTAssertFalse(circle.isEnabled)
        XCTAssertTrue(renderer.view(for: "circle") === circle)
        renderer.close()
        circle.sendActions(for: .touchUpInside)
        XCTAssertNil(renderer.view(for: "circle"))
    }

    @MainActor
    func testTextFieldStateSyncAndInputLifecycle() async throws {
        let engine = TXTemplateEngine()
        let renderer = TXNativeRenderer(host: UIView(), engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        let source = try String(
            contentsOf: XCTUnwrap(Bundle.main.url(forResource: "text-field", withExtension: "json")), encoding: .utf8)
        var ready: XCTestExpectation? = expectation(description: "load")
        engine.onError = { XCTFail($0) }
        engine.onBatch = { operations in
            try renderer.apply(operations)
            ready?.fulfill()
            ready = nil
        }
        engine.load(source, width: 320)
        await fulfillment(of: [try XCTUnwrap(ready)], timeout: 5)
        let input = try XCTUnwrap(renderer.view(for: "input") as? UITextField)
        XCTAssertEqual(input.placeholder, "输入姓名 / Name")
        XCTAssertEqual(input.font?.pointSize, 16)
        XCTAssertEqual(input.textRect(forBounds: input.bounds).minX, 13)
        ready = expectation(description: "input")
        input.text = "中文输入"
        input.sendActions(for: .editingChanged)
        await fulfillment(of: [try XCTUnwrap(ready)], timeout: 5)
        XCTAssertEqual(renderer.resolvedNode("mirror")?.text, "当前值：中文输入")
        XCTAssertEqual(renderer.resolvedNode("count")?.text, "输入事件：1")
        XCTAssertTrue(renderer.view(for: "input") === input)
        ready = expectation(description: "external update")
        engine.updateData(#"{"value":"external"}"#)
        await fulfillment(of: [try XCTUnwrap(ready)], timeout: 5)
        XCTAssertEqual(input.text, "external")
        XCTAssertEqual(renderer.resolvedNode("count")?.text, "输入事件：1")
        ready = expectation(description: "disabled")
        engine.updateData(#"{"disabled":true}"#)
        await fulfillment(of: [try XCTUnwrap(ready)], timeout: 5)
        XCTAssertFalse(input.isEnabled)
        try renderer.apply([
            .property("input", .props, "disabled", nil), .property("input", .props, "placeholder", nil),
        ])
        XCTAssertTrue(input.isEnabled)
        XCTAssertEqual(input.placeholder, "")
        renderer.close()
        input.text = "stale"
        input.sendActions(for: .editingChanged)
        XCTAssertNil(renderer.view(for: "input"))
    }

    @MainActor
    func testScrollBarEnableUpdatesAndResetsWithoutReplacingViews() throws {
        let engine = TXTemplateEngine()
        let renderer = TXNativeRenderer(host: UIView(), engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        for type in ["Scroll", "List"] {
            let id = type.lowercased()
            var operations: [TXRenderOperation] = [.create(id, type)]
            if type == "List" { operations.append(.property(id, .props, "virtualList", .boolean(true))) }
            operations += [.root(id), .layout(id, CGRect(x: 0, y: 0, width: 100, height: 80))]
            try renderer.apply(operations)
            let view = try XCTUnwrap(renderer.view(for: id) as? UIScrollView)
            XCTAssertTrue(view.showsVerticalScrollIndicator)
            try renderer.apply([.property(id, .props, "scrollBarEnable", .boolean(false))])
            XCTAssertFalse(view.showsVerticalScrollIndicator)
            XCTAssertFalse(view.showsHorizontalScrollIndicator)
            XCTAssertTrue(view.isScrollEnabled)
            try renderer.apply([.property(id, .props, "orientation", .string("horizontal"))])
            XCTAssertFalse(view.showsHorizontalScrollIndicator)
            try renderer.apply([.property(id, .props, "scrollBarEnable", nil)])
            XCTAssertTrue(view.showsHorizontalScrollIndicator)
            XCTAssertFalse(view.showsVerticalScrollIndicator)
            XCTAssertTrue(renderer.view(for: id) === view)
        }
    }

    @MainActor
    func testOpacityAndAlphaColorRemainIndependentAndReset() throws {
        let engine = TXTemplateEngine()
        let renderer = TXNativeRenderer(host: UIView(), engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        try renderer.apply([
            .create("layer", "View"), .root("layer"),
            .property("layer", .style, "backgroundColor", .string("#FFFFFF80")),
            .property("layer", .style, "opacity", .number(0.4)),
            .layout("layer", CGRect(x: 40, y: 10, width: 140, height: 80)),
        ])
        let view = try XCTUnwrap(renderer.view(for: "layer"))
        XCTAssertEqual(view.layer.opacity, 0.4, accuracy: 0.0001)
        XCTAssertEqual(try XCTUnwrap(view.backgroundColor?.cgColor.alpha), CGFloat(128) / 255, accuracy: 0.0001)
        XCTAssertEqual(view.frame, CGRect(x: 40, y: 10, width: 140, height: 80))
        try renderer.apply([.property("layer", .style, "opacity", .number(0.8))])
        XCTAssertTrue(renderer.view(for: "layer") === view)
        XCTAssertEqual(view.layer.opacity, 0.8, accuracy: 0.0001)
        try renderer.apply([.property("layer", .style, "opacity", nil)])
        XCTAssertEqual(view.layer.opacity, 1)
        XCTAssertEqual(try XCTUnwrap(view.backgroundColor?.cgColor.alpha), CGFloat(128) / 255, accuracy: 0.0001)
    }

    @MainActor
    func testDisplayNoneHidesSubtreeAndShadowAndRestoresIdentity() throws {
        let engine = TXTemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 200, height: 200))
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        try renderer.apply([
            .create("root", "View"), .create("child", "Button"), .root("root"), .insert("root", "child", 0),
            .layout("root", CGRect(x: 0, y: 0, width: 100, height: 100)),
            .layout("child", CGRect(x: 0, y: 0, width: 80, height: 30)),
            .property(
                "root", .style, "boxShadow",
                .array([.array([.number(0), .number(2), .number(4), .number(0), .number(0), .string("#00000080")])])),
        ])
        let root = try XCTUnwrap(renderer.view(for: "root"))
        let child = try XCTUnwrap(renderer.view(for: "child"))
        XCTAssertFalse(root.isHidden)
        let shownLayers = host.layer.sublayers?.count ?? 0
        try renderer.apply([.property("root", .style, "display", .string("none"))])
        XCTAssertTrue(root.isHidden)
        XCTAssertNil(root.hitTest(CGPoint(x: 10, y: 10), with: nil))
        XCTAssertLessThan(host.layer.sublayers?.count ?? 0, shownLayers)
        try renderer.apply([.property("child", .props, "text", .string("updated while hidden"))])
        try renderer.apply([.property("root", .style, "display", nil)])
        XCTAssertFalse(root.isHidden)
        XCTAssertTrue(renderer.view(for: "root") === root)
        XCTAssertTrue(renderer.view(for: "child") === child)
        XCTAssertEqual((child as? UIButton)?.title(for: .normal), "updated while hidden")
        XCTAssertEqual(host.layer.sublayers?.count ?? 0, shownLayers)
    }

    @MainActor
    private func displayCell(_ collection: UICollectionView, item: Int) -> UICollectionViewCell? {
        let layout = collection.collectionViewLayout as? UICollectionViewFlowLayout
        collection.scrollToItem(
            at: IndexPath(item: item, section: 0), at: layout?.scrollDirection == .horizontal ? .left : .top,
            animated: false)
        collection.layoutIfNeeded()
        return collection.cellForItem(at: IndexPath(item: item, section: 0))
    }

    @MainActor
    func testVariableListKeepsAnchorAcrossDataChanges() async throws {
        let engine = TXTemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 390, height: 600))
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        engine.onError = { XCTFail($0) }
        func waitForBatch(_ action: () -> Void, until predicate: @escaping () -> Bool) async {
            let ready = expectation(description: "list batch applied")
            var seen = false
            engine.onBatch = { operations in
                try renderer.apply(operations)
                if !seen, predicate() {
                    seen = true
                    ready.fulfill()
                }
            }
            action()
            await fulfillment(of: [ready], timeout: 5)
        }
        let url = try XCTUnwrap(Bundle.main.url(forResource: "list-stress", withExtension: "json"))
        let source = try String(contentsOf: url, encoding: .utf8)
        await waitForBatch(
            { engine.load(source, width: 390) },
            until: {
                renderer.resolvedNode("feed/0/photo/cell/root") != nil
            })
        let collection = try XCTUnwrap(renderer.view(for: "feed") as? UICollectionView)
        _ = displayCell(collection, item: 8)
        try await Task.sleep(nanoseconds: 200_000_000)
        collection.layoutIfNeeded()
        func itemIDs() -> [String] {
            guard case .array(let items) = renderer.resolvedNode("feed")?.props?["listItems"] else { return [] }
            return items.compactMap { item in
                guard case .object(let values) = item, case .string(let id) = values["id"] else { return nil }
                return id
            }
        }
        func anchor() throws -> (String, CGFloat) {
            let index = try XCTUnwrap(collection.indexPathsForVisibleItems.min(by: { $0.item < $1.item }))
            let frame = try XCTUnwrap(collection.layoutAttributesForItem(at: index)?.frame)
            return (itemIDs()[index.item], frame.minY - collection.contentOffset.y)
        }
        let before = try anchor()
        let originalHeight = try XCTUnwrap(renderer.resolvedNode(before.0)).height
        for (buttonID, count) in [("prepend", 121), ("reorder", 120), ("grow", 120)] {
            let button = try XCTUnwrap(renderer.view(for: buttonID) as? UIButton)
            await waitForBatch(
                { button.sendActions(for: .touchUpInside) },
                until: {
                    itemIDs().count == count
                        && (buttonID != "grow" || renderer.resolvedNode(before.0)?.height == originalHeight + 60)
                })
            try await Task.sleep(nanoseconds: 200_000_000)
            collection.layoutIfNeeded()
            let after = try anchor()
            XCTAssertEqual(after.0, before.0, buttonID)
            XCTAssertEqual(after.1, before.1, accuracy: 1, buttonID)
        }
        XCTAssertEqual(try XCTUnwrap(renderer.resolvedNode(before.0)).height, originalHeight + 60, accuracy: 1)
    }

    @MainActor
    func testScrollViewportContentAndBothAxes() async throws {
        let engine = TXTemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 390, height: 600))
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        let source = try String(
            contentsOf: XCTUnwrap(Bundle.main.url(forResource: "scroll", withExtension: "json")), encoding: .utf8)
        let ready = expectation(description: "Scroll content laid out")
        var seen = false
        engine.onError = { XCTFail($0) }
        engine.onBatch = { operations in
            try renderer.apply(operations)
            if !seen, renderer.view(for: "body")?.frame.height ?? 0 > 2000 {
                seen = true
                ready.fulfill()
            }
        }
        engine.load(source, width: 390)
        await fulfillment(of: [ready], timeout: 5)
        let vertical = try XCTUnwrap(renderer.view(for: "vertical") as? UIScrollView)
        let horizontal = try XCTUnwrap(renderer.view(for: "horizontal") as? UIScrollView)
        XCTAssertEqual(vertical.frame.height, 260)
        XCTAssertGreaterThan(vertical.contentSize.height, 2000)
        XCTAssertGreaterThan(horizontal.contentSize.width, 1400)
        XCTAssertTrue(vertical.panGestureRecognizer.isEnabled)
        XCTAssertNil(vertical.layer.mask)
        vertical.contentOffset.y = vertical.contentSize.height - vertical.bounds.height
        horizontal.contentOffset.x = horizontal.contentSize.width - horizontal.bounds.width
        XCTAssertGreaterThan(vertical.contentOffset.y, 1800)
        XCTAssertGreaterThan(horizontal.contentOffset.x, 1000)
        renderer.close()
        XCTAssertNil(renderer.view(for: "body"))
    }

    @MainActor
    func testListImageCompletionAfterWindowRecycleIsIgnored() async throws {
        let engine = TXTemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 390, height: 600))
        let loader = RendererImageLoader()
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: loader)
        defer {
            renderer.close()
            engine.close()
        }
        let url = try XCTUnwrap(Bundle.main.url(forResource: "rich-list", withExtension: "json"))
        let source = try String(contentsOf: url, encoding: .utf8)
        let ready = expectation(description: "first image cell is indexed")
        var readySeen = false
        engine.onError = { XCTFail($0) }
        engine.onBatch = { operations in
            try renderer.apply(operations)
            if !readySeen, renderer.resolvedNode("feed/0/photo/cell/image") != nil {
                readySeen = true
                ready.fulfill()
            }
        }
        engine.load(source, width: 390)
        await fulfillment(of: [ready], timeout: 5)

        let collection = try XCTUnwrap(renderer.view(for: "feed") as? UICollectionView)
        let firstCell = try XCTUnwrap(
            displayCell(collection, item: 0))
        let image = try XCTUnwrap(renderer.view(for: "feed/0/photo/cell/image") as? TXNativeImageView)
        let initialRequests = loader.requests.count
        XCTAssertGreaterThan(initialRequests, 0)
        collection.delegate?.collectionView?(
            collection, didEndDisplaying: firstCell, forItemAt: IndexPath(item: 0, section: 0))
        collection.reloadItems(at: [IndexPath(item: 0, section: 0)])
        _ = try XCTUnwrap(
            displayCell(collection, item: 0))
        XCTAssertTrue(renderer.view(for: "feed/0/photo/cell/image") === image)
        XCTAssertEqual(loader.requests.count, initialRequests)
        let recycled = expectation(description: "first image cell leaves Core window")
        var recycledSeen = false
        engine.onBatch = { operations in
            try renderer.apply(operations)
            if !recycledSeen, renderer.resolvedNode("feed/0/photo/cell/image") == nil {
                recycledSeen = true
                recycled.fulfill()
            }
        }
        engine.setListWindow("feed", first: 0, count: 0)
        await fulfillment(of: [recycled], timeout: 5)
        XCTAssertTrue(loader.requests[0].cancelled)
        for completion in loader.completions { completion(UIImage(systemName: "photo")) }
        XCTAssertNil(image.image)
        XCTAssertFalse(renderer.view(for: "feed/0/photo/cell/image") === image)
    }

    @MainActor
    func testRichListImageNestedViewsAndCellButton() async throws {
        let engine = TXTemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 390, height: 600))
        let loader = RendererImageLoader()
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: loader)
        defer {
            renderer.close()
            engine.close()
        }
        let url = try XCTUnwrap(Bundle.main.url(forResource: "rich-list", withExtension: "json"))
        let source = try String(contentsOf: url, encoding: .utf8)
        let ready = expectation(description: "rich cell window")
        var readySeen = false
        engine.onError = { XCTFail($0) }
        engine.onBatch = { operations in
            try renderer.apply(operations)
            if !readySeen, renderer.resolvedNode("feed/0/photo/cell/image") != nil {
                readySeen = true
                ready.fulfill()
            }
        }
        engine.load(source, width: 390)
        await fulfillment(of: [ready], timeout: 5)
        let collection = try XCTUnwrap(renderer.view(for: "feed") as? UICollectionView)
        XCTAssertEqual(collection.numberOfItems(inSection: 0), 24)
        _ = try XCTUnwrap(
            displayCell(collection, item: 0))
        XCTAssertNil(renderer.view(for: "feed/0/photo/cell/header"))
        let rowRoot = try XCTUnwrap(renderer.view(for: "feed/0/photo/cell/root"))
        let title = try XCTUnwrap(renderer.view(for: "feed/0/photo/cell/title"))
        XCTAssertTrue(title.superview === rowRoot)
        XCTAssertNotNil(renderer.view(for: "feed/0/photo/cell/image-frame"))
        let image = try XCTUnwrap(renderer.view(for: "feed/0/photo/cell/image") as? TXNativeImageView)
        XCTAssertGreaterThan(loader.requests.count, 0)
        for completion in loader.completions { completion(UIImage(systemName: "photo")) }
        XCTAssertNotNil(image.image)
        let selected = expectation(description: "cell press reaches instance state")
        engine.onBatch = { operations in
            try renderer.apply(operations)
            if renderer.resolvedNode("selection")?.text == "已选行：0" { selected.fulfill() }
        }
        let button = try XCTUnwrap(renderer.view(for: "feed/0/photo/cell/tap") as? UIButton)
        button.sendActions(for: .touchUpInside)
        await fulfillment(of: [selected], timeout: 5)
    }

    @MainActor
    func testHorizontalListUsesHorizontalCollectionAndFarWindow() async throws {
        let engine = TXTemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 390, height: 240))
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        let url = try XCTUnwrap(Bundle.main.url(forResource: "horizontal-list", withExtension: "json"))
        let source = try String(contentsOf: url, encoding: .utf8)
        let initial = expectation(description: "horizontal initial window")
        var initialSeen = false
        engine.onError = { XCTFail($0) }
        engine.onBatch = { operations in
            try renderer.apply(operations)
            if !initialSeen, renderer.resolvedNode("feed/0/photo/cell/root") != nil {
                initialSeen = true
                initial.fulfill()
            }
        }
        engine.load(source, width: 390)
        await fulfillment(of: [initial], timeout: 5)
        let collection = try XCTUnwrap(renderer.view(for: "feed") as? UICollectionView)
        XCTAssertTrue(collection.panGestureRecognizer.isEnabled)
        XCTAssertNil(collection.layer.mask)
        let layout = try XCTUnwrap(collection.collectionViewLayout as? UICollectionViewFlowLayout)
        XCTAssertEqual(layout.scrollDirection, .horizontal)
        XCTAssertEqual(collection.numberOfItems(inSection: 0), 24)
        collection.layoutIfNeeded()
        XCTAssertGreaterThan(collection.contentSize.width, collection.bounds.width)
        let far = expectation(description: "horizontal far window")
        engine.onBatch = { operations in
            try renderer.apply(operations)
            if renderer.resolvedNode("feed/23/photo/cell/root") != nil { far.fulfill() }
        }
        collection.setContentOffset(
            CGPoint(x: collection.contentSize.width - collection.bounds.width, y: 0), animated: false)
        collection.layoutIfNeeded()
        collection.delegate?.scrollViewDidScroll?(collection)
        await fulfillment(of: [far], timeout: 5)
        XCTAssertNotNil(renderer.resolvedNode("feed/0/photo/cell/root"))
    }

    @MainActor
    func testVirtualListMovesCoreWindowAndResetsOnReload() async throws {
        let engine = TXTemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 200, height: 120))
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        let rows = (0..<50).map { "{\"key\":\"\($0)\",\"type\":\"title\",\"title\":\"Item \($0)\"}" }
            .joined(separator: ",")
        let source =
            """
            {"template":{"components":{"Cell":{"props":{"title":"string"},"root":{"id":"root","type":"Text","props":{"text":"${props.title}"},"style":{"height":44}}}},"root":{"id":"feed","type":"List","props":{"items":"${data.rows}"},"style":{"height":120},"cells":{"title":{"component":"Cell","props":{"title":"${item.title}"}}}}},"data":{"rows":[\(rows)]}}
            """
        let initial = expectation(description: "initial cell window")
        var initialSeen = false
        engine.onError = { XCTFail($0) }
        engine.onBatch = { operations in
            try renderer.apply(operations)
            if !initialSeen, renderer.resolvedNode("feed") != nil {
                XCTAssertNotNil(renderer.resolvedNode("feed/0/title/cell/root"))
                XCTAssertNotNil(renderer.resolvedNode("feed/3/title/cell/root"))
                XCTAssertNil(renderer.resolvedNode("feed/4/title/cell/root"))
                initialSeen = true
                initial.fulfill()
            }
        }
        engine.load(source, width: 200)
        await fulfillment(of: [initial], timeout: 5)
        let collection = try XCTUnwrap(renderer.view(for: "feed") as? UICollectionView)
        XCTAssertTrue(collection.panGestureRecognizer.isEnabled)
        XCTAssertNil(collection.layer.mask)
        XCTAssertEqual(collection.numberOfItems(inSection: 0), 50)
        collection.layoutIfNeeded()
        XCTAssertGreaterThan(collection.contentSize.height, collection.bounds.height)
        XCTAssertNil(renderer.resolvedNode("feed/49/title/cell/root"))
        let first = IndexPath(item: 0, section: 0)
        _ = try XCTUnwrap(displayCell(collection, item: first.item))
        XCTAssertNotNil(renderer.view(for: "feed/0/title/cell/root"))
        let moved = expectation(description: "far cell window")
        engine.onBatch = { operations in
            try renderer.apply(operations)
            if renderer.resolvedNode("feed/40/title/cell/root") != nil { moved.fulfill() }
        }
        engine.setListWindow("feed", first: 40, count: 16)
        await fulfillment(of: [moved], timeout: 5)
        XCTAssertNotNil(renderer.resolvedNode("feed/0/title/cell/root"))
        _ = try XCTUnwrap(
            displayCell(collection, item: 40))
        XCTAssertNotNil(renderer.view(for: "feed/40/title/cell/root"))
        let reloaded = expectation(description: "reload resets visible window")
        var reloadedSeen = false
        engine.onBatch = { operations in
            try renderer.apply(operations)
            if !reloadedSeen, renderer.resolvedNode("feed/0/title/cell/root") != nil {
                reloadedSeen = true
                reloaded.fulfill()
            }
        }
        engine.load(source, width: 200)
        await fulfillment(of: [reloaded], timeout: 5)
        XCTAssertNil(renderer.resolvedNode("feed/40/title/cell/root"))
    }

    @MainActor
    func testVirtualListCreatesVisibleCellsAndPrefetchesNearbyCells() async throws {
        let engine = TXTemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 200, height: 120))
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        var operations: [TXRenderOperation] = [
            .create("list", "List"),
            .property("list", .props, "virtualList", .boolean(true)),
            .property(
                "list", .props, "listItems",
                .array(
                    (0..<50).map { index in
                        .object([
                            "id": .string("list/\(index)/title/cell/root"), "key": .string("\(index)"),
                            "type": .string("title"), "estimatedHeight": .number(44), "estimatedWidth": .number(200),
                        ])
                    })),
            .root("list"),
            .layout("list", CGRect(x: 0, y: 0, width: 200, height: 120)),
        ]
        for index in 0..<50 {
            let id = "list/\(index)/title/cell/root"
            operations.append(.create(id, "Text"))
            operations.append(.property(id, .props, "text", .string("Item \(index)")))
            operations.append(.insert("list", id, index))
            operations.append(.layout(id, CGRect(x: 0, y: index * 44, width: 200, height: 44)))
        }
        try renderer.apply(operations)
        let collection = try XCTUnwrap(renderer.view(for: "list") as? UICollectionView)
        collection.layoutIfNeeded()
        XCTAssertNil(renderer.view(for: "list/49/title/cell/root"))
        XCTAssertLessThan(collection.visibleCells.count, 8)
        let prefetch = try XCTUnwrap(collection.prefetchDataSource)
        prefetch.collectionView(collection, prefetchItemsAt: [IndexPath(item: 3, section: 0)])
        let preloaded = expectation(description: "next main frame preloads cell")
        DispatchQueue.main.asyncAfter(deadline: .now() + 0.15) { preloaded.fulfill() }
        await fulfillment(of: [preloaded], timeout: 5)
        XCTAssertNotNil(renderer.view(for: "list/3/title/cell/root"))
        prefetch.collectionView?(collection, cancelPrefetchingForItemsAt: [IndexPath(item: 3, section: 0)])
        XCTAssertNotNil(renderer.view(for: "list/3/title/cell/root"))
    }

    private let a2uiCreate =
        #"{"version":"v0.9.1","createSurface":{"surfaceId":"ios","catalogId":"https://a2ui.org/specification/v0_9_1/catalogs/basic/catalog.json"}}"#
    private let a2uiComponents =
        #"{"version":"v0.9.1","updateComponents":{"surfaceId":"ios","components":[{"id":"root","component":"Column","children":["title","button"]},{"id":"title","component":"Text","text":{"path":"/title"}},{"id":"button","component":"Button","child":"label","action":{"event":{"name":"tap","context":{"clicks":{"path":"/clicks"}}}}},{"id":"label","component":"Text","text":"Tap"}]}}"#
    private let a2uiData =
        #"{"version":"v0.9.1","updateDataModel":{"surfaceId":"ios","path":"/","value":{"title":"initial","clicks":1}}}"#
    private let a2uiDelete = #"{"version":"v0.9.1","deleteSurface":{"surfaceId":"ios"}}"#

    @MainActor
    func testTextContentUpdateKeepsAppearance() throws {
        let engine = TXTemplateEngine()
        let renderer = TXNativeRenderer(
            host: UIView(frame: CGRect(x: 0, y: 0, width: 200, height: 100)),
            engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        try renderer.apply([
            .create("text", "Text"),
            .property("text", .props, "text", .string("before")),
            .property("text", .style, "backgroundColor", .string("#ff0000")),
            .property("text", .style, "overflow", .string("visible")),
            .root("text"),
            .layout("text", CGRect(x: 0, y: 0, width: 100, height: 40)),
        ])
        let view = try XCTUnwrap(renderer.view(for: "text"))
        try renderer.apply([.property("text", .props, "text", .string("after"))])
        XCTAssertEqual(view.backgroundColor, UIColor.red)
        XCTAssertFalse(view.clipsToBounds)
        XCTAssertEqual(view.accessibilityLabel, "after")
    }

    @MainActor
    func testButtonTitleUpdateDoesNotAnimateOrReplaceLabel() async throws {
        let engine = TXTemplateEngine()
        let controller = UIViewController()
        let window = UIWindow(frame: CGRect(x: 0, y: 0, width: 390, height: 240))
        let previousWindow = UIApplication.shared.windows.first { $0.isKeyWindow }
        window.rootViewController = controller
        window.makeKeyAndVisible()
        let renderer = TXNativeRenderer(host: controller.view, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
            window.isHidden = true
            previousWindow?.makeKey()
        }
        try renderer.apply([
            .create("button", "Button"), .property("button", .props, "text", .string("选中")),
            .event("button", "press"), .root("button"),
            .layout("button", CGRect(x: 20, y: 20, width: 140, height: 40)),
        ])
        controller.view.layoutIfNeeded()
        try await Task.sleep(nanoseconds: 300_000_000)
        let button = try XCTUnwrap(renderer.view(for: "button") as? UIButton)
        let label = try XCTUnwrap(button.titleLabel)
        for title in ["已选中", "选中", "已选中"] {
            try renderer.apply([.property("button", .props, "text", .string(title))])
            button.layoutIfNeeded()
            XCTAssertTrue(renderer.view(for: "button") === button)
            XCTAssertTrue(button.titleLabel === label)
            XCTAssertEqual(button.currentTitle, title)
            XCTAssertEqual(label.text, title)
            XCTAssertTrue(label.layer.animationKeys()?.isEmpty ?? true, "title updates must not fade the label")
            try await Task.sleep(nanoseconds: 30_000_000)
            XCTAssertEqual(label.layer.presentation()?.opacity ?? label.layer.opacity, 1, accuracy: 0.01)
        }
        for highlighted in [true, false] {
            button.isHighlighted = highlighted
            button.layoutIfNeeded()
            try await Task.sleep(nanoseconds: 30_000_000)
            XCTAssertEqual(label.text, "已选中")
            XCTAssertEqual(label.layer.presentation()?.opacity ?? label.layer.opacity, 1, accuracy: 0.01)
            XCTAssertTrue(label.layer.animationKeys()?.isEmpty ?? true)
        }
    }

    @MainActor
    func testTextLayoutRefreshesForWidthAndStyleOnSameView() throws {
        let engine = TXTemplateEngine()
        let renderer = TXNativeRenderer(host: UIView(), engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        let wide = CGRect(x: 0, y: 0, width: 150, height: 100)
        let narrow = CGRect(x: 0, y: 0, width: 60, height: 100)
        try renderer.apply([
            .create("t", "Text"), .root("t"), .property("t", .props, "text", .string("one two three four")),
            .layout("t", wide),
        ])
        let view = try XCTUnwrap(renderer.view(for: "t") as? TXNativeTextView)
        func pixels() -> Data {
            UIGraphicsImageRenderer(size: wide.size).pngData { _ in view.draw(view.bounds) }
        }
        let initial = pixels()
        try renderer.apply([.layout("t", narrow)])
        XCTAssertNotEqual(pixels(), initial)
        try renderer.apply([.layout("t", wide)])
        XCTAssertEqual(pixels(), initial)
        try renderer.apply([.property("t", .style, "color", .string("#ff0000"))])
        XCTAssertNotEqual(pixels(), initial)
    }

    @MainActor
    func testPlainViewAddsAndClearsOptionalDrawingAndInteraction() throws {
        let engine = TXTemplateEngine()
        let renderer = TXNativeRenderer(host: UIView(), engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        try renderer.apply([
            .create("v", "View"), .root("v"),
            .layout("v", CGRect(x: 0, y: 0, width: 80, height: 40)),
        ])
        let view = try XCTUnwrap(renderer.view(for: "v"))
        XCTAssertTrue(view.clipsToBounds)
        XCTAssertNil(view.layer.mask)
        XCTAssertTrue(view.gestureRecognizers?.isEmpty ?? true)
        try renderer.apply([
            .property("v", .style, "borderTopLeftRadius", .number(8)),
            .property("v", .style, "borderWidth", .number(2)), .event("v", "tap"),
        ])
        XCTAssertNotNil(view.layer.mask)
        let border = try XCTUnwrap(view.layer.sublayers?.first)
        let tap = try XCTUnwrap(view.gestureRecognizers?.first)
        XCTAssertTrue(tap.isEnabled)
        try renderer.apply([
            .property("v", .style, "borderTopLeftRadius", nil),
            .property("v", .style, "borderWidth", nil), .event("v", ""),
        ])
        XCTAssertNil(view.layer.mask)
        XCTAssertNil(border.superlayer)
        XCTAssertTrue(view.clipsToBounds)
        XCTAssertFalse(tap.isEnabled)
    }

    @MainActor
    func testBorderSidesAndIndependentCornerRadius() async throws {
        let engine = TXTemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 200, height: 200))
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        let mounted = expectation(description: "border mounted")
        engine.onError = { XCTFail($0) }
        engine.onBatch = { operations in
            try renderer.apply(operations)
            mounted.fulfill()
        }
        engine.load(
            ##"{"template":{"root":{"id":"view","type":"View","style":{"width":100,"height":100,"borderWidth":[4,5,4,8],"borderColor":["#0000ff","#00ff00","#0000ff","#ff0000"],"borderTopLeftRadius":["20%","20%"],"borderTopRightRadius":[5,18],"borderBottomRightRadius":0,"borderBottomLeftRadius":0}}},"data":{}}"##,
            width: 200)
        await fulfillment(of: [mounted], timeout: 5)
        let view = try XCTUnwrap(renderer.view(for: "view"))
        let mask = try XCTUnwrap(view.layer.mask as? CAShapeLayer)
        let path = try XCTUnwrap(mask.path)
        XCTAssertFalse(UIBezierPath(cgPath: path).contains(CGPoint(x: 1, y: 1)))
        XCTAssertTrue(UIBezierPath(cgPath: path).contains(CGPoint(x: 50, y: 1)))
        XCTAssertNotNil(view.layer.sublayers?.first?.contents)
        let borderImage = try XCTUnwrap(view.layer.sublayers?.first?.contents) as! CGImage
        var pixels = [UInt8](repeating: 0, count: 100 * 100 * 4)
        let bitmap = try XCTUnwrap(
            CGContext(
                data: &pixels, width: 100, height: 100,
                bitsPerComponent: 8, bytesPerRow: 400,
                space: CGColorSpaceCreateDeviceRGB(),
                bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue))
        bitmap.translateBy(x: 0, y: 100)
        bitmap.scaleBy(x: 1, y: -1)
        bitmap.draw(borderImage, in: CGRect(x: 0, y: 0, width: 100, height: 100))
        XCTAssertEqual(pixels[(10 * 100 + 50) * 4 + 3], 0)
    }

    @MainActor
    func testMultipleOuterAndInsetShadowsFollowView() async throws {
        let engine = TXTemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 200, height: 200))
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        let mounted = expectation(description: "shadows mounted")
        engine.onError = { XCTFail($0) }
        engine.onBatch = { operations in
            try renderer.apply(operations)
            mounted.fulfill()
        }
        engine.load(
            ##"{"template":{"root":{"id":"box","type":"View","style":{"width":100,"height":80,"borderRadius":12,"boxShadow":[[2,3,8,1,0,"#12345678"],[0,0,4,-2,1,"#abcdef"]]}}},"data":{}}"##,
            width: 200)
        await fulfillment(of: [mounted], timeout: 5)
        let box = try XCTUnwrap(renderer.view(for: "box"))
        XCTAssertTrue(box.clipsToBounds)
        XCTAssertEqual(host.layer.sublayers?.filter { $0.shadowPath != nil }.count, 1)
        XCTAssertEqual(box.layer.sublayers?.filter { $0.shadowPath != nil }.count, 1)
        XCTAssertEqual(host.layer.sublayers?.first?.shadowRadius, 4)
        try renderer.apply([.layout("box", CGRect(x: 20, y: 10, width: 100, height: 80))])
        XCTAssertEqual(host.layer.sublayers?.first?.frame.origin, CGPoint(x: 20, y: 10))
        try renderer.apply([.property("box", .style, "boxShadow", .array([]))])
        XCTAssertEqual(host.layer.sublayers?.filter { $0.shadowPath != nil }.count, 0)
    }

    @MainActor
    func testRoundedCardClipsContentWithoutClippingShadow() async throws {
        let engine = TXTemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 200, height: 200))
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        engine.onError = { XCTFail($0) }
        var done = expectation(description: "rounded card mounted")
        engine.onBatch = { operations in
            try renderer.apply(operations)
            done.fulfill()
        }
        engine.load(
            #"""
            {"template":{"root":{"id":"card","type":"Card","style":{"width":120,"height":80,"borderRadius":"${data.radius}","overflow":"${data.overflow}"},"children":[
              {"id":"body","type":"View","style":{"width":120,"height":80,"backgroundColor":"#ff0000","borderRadius":8},"children":[
                {"id":"image","type":"Image","props":{"url":"asset://cover"},"style":{"width":120,"height":80}}
              ]}
            ]}},"data":{"radius":20,"overflow":"hidden"}}
            """#, width: 200)
        await fulfillment(of: [done], timeout: 5)
        let card = try XCTUnwrap(renderer.view(for: "card") as? TXNativeCardView)
        let body = try XCTUnwrap(renderer.view(for: "body"))
        XCTAssertTrue(body.superview === card.contentView)
        XCTAssertTrue(card.contentView.clipsToBounds)
        XCTAssertFalse(card.layer.masksToBounds)
        XCTAssertGreaterThan(card.layer.shadowOpacity, 0)
        XCTAssertEqual(card.layer.shadowOpacity, Float(0x14) / 255, accuracy: 0.0001)
        XCTAssertEqual(card.layer.shadowRadius, 8)
        XCTAssertEqual(card.layer.shadowOffset, CGSize(width: 0, height: 3))
        XCTAssertEqual(card.layer.cornerRadius, 20)
        XCTAssertEqual(body.layer.cornerRadius, 8)
        XCTAssertTrue(body.clipsToBounds)
        done = expectation(description: "rounded card updated")
        engine.updateData(#"{"radius":8,"overflow":"visible"}"#)
        await fulfillment(of: [done], timeout: 5)
        XCTAssertEqual(card.layer.cornerRadius, 8)
        XCTAssertFalse(card.contentView.clipsToBounds)
        XCTAssertGreaterThan(card.layer.shadowOpacity, 0)
    }

    @MainActor
    func testA2UIListsScrollBothAxesAndRetainActionsAfterUpdates() async throws {
        let engine = TXA2UIEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 300, height: 650))
        host.backgroundColor = .white
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        var done = expectation(description: "A2UI lists mounted")
        engine.onError = { XCTFail($0) }
        engine.onBatch = { operations in
            try renderer.apply(operations)
            done.fulfill()
        }
        let url = try XCTUnwrap(Bundle.main.url(forResource: "a2ui-list", withExtension: "json"))
        let messages = try XCTUnwrap(JSONSerialization.jsonObject(with: Data(contentsOf: url)) as? [[String: Any]])
        for message in messages {
            try engine.applyMessage(
                String(decoding: JSONSerialization.data(withJSONObject: message), as: UTF8.self), width: 300)
        }
        await fulfillment(of: [done], timeout: 5)
        let horizontal = try XCTUnwrap(renderer.view(for: "horizontal") as? UIScrollView)
        let vertical = try XCTUnwrap(renderer.view(for: "vertical") as? UIScrollView)
        XCTAssertGreaterThan(horizontal.contentSize.width, horizontal.bounds.width + 300)
        XCTAssertGreaterThan(horizontal.bounds.height, 60)
        XCTAssertEqual(vertical.bounds.height, 420, accuracy: 1)
        XCTAssertGreaterThan(vertical.contentSize.height, vertical.bounds.height + 100)
        XCTAssertTrue(horizontal.clipsToBounds)
        horizontal.contentOffset.x = horizontal.contentSize.width - horizontal.bounds.width
        vertical.contentOffset.y = vertical.contentSize.height - vertical.bounds.height
        XCTAssertGreaterThan(horizontal.contentOffset.x, 300)
        XCTAssertGreaterThan(vertical.contentOffset.y, 100)
        var action: String?
        engine.onAction = { action = $0 }
        try XCTUnwrap(renderer.view(for: "button4") as? UIButton).sendActions(for: .touchUpInside)
        XCTAssertTrue(action?.contains("choose") == true)
        XCTAssertTrue(action?.contains("\"index\":4") == true)
        let attachment = XCTAttachment(
            image: UIGraphicsImageRenderer(size: host.bounds.size).image { host.layer.render(in: $0.cgContext) })
        attachment.name = "A2UI-list-scrolled-to-last-card"
        attachment.lifetime = .keepAlways
        add(attachment)
        done = expectation(description: "short list clamps offset")
        try engine.applyMessage(
            #"{"version":"v0.9.1","updateDataModel":{"surfaceId":"scroll-list","path":"/items","value":[{"title":"Only item"}]}}"#,
            width: 300)
        await fulfillment(of: [done], timeout: 5)
        XCTAssertTrue(renderer.view(for: "horizontal") === horizontal)
        XCTAssertTrue(renderer.view(for: "vertical") === vertical)
        XCTAssertLessThan(vertical.bounds.height, 100)
        XCTAssertEqual(vertical.contentOffset.y, 0, accuracy: 1)
        done = expectation(description: "resize list viewport")
        engine.resize(240)
        await fulfillment(of: [done], timeout: 5)
        XCTAssertLessThanOrEqual(horizontal.bounds.width, 240)
        XCTAssertGreaterThan(horizontal.contentSize.width, horizontal.bounds.width)
    }

    @MainActor
    func testStyledA2UINestedShadowsAndCardBackgroundRemoval() async throws {
        let engine = TXA2UIEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 300, height: 180))
        host.backgroundColor = .white
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        var done = expectation(description: "nested styled cards")
        engine.onError = { XCTFail($0) }
        engine.onBatch = { operations in
            try renderer.apply(operations)
            done.fulfill()
        }
        let fixture = #"""
            [
              {
                "version": "v0.9.1",
                "createSurface": {
                  "surfaceId": "shadow",
                  "catalogId": "urn:templatex:a2ui:catalog:styled:v1"
                }
              },
              {
                "version": "v0.9.1",
                "updateComponents": {
                  "surfaceId": "shadow",
                  "components": [
                    {
                      "id": "root",
                      "component": "Column",
                      "children": [
                        "outer"
                      ],
                      "backgroundColor": "#F3F6FA"
                    },
                    {
                      "id": "outer",
                      "component": "Card",
                      "child": "body"
                    },
                    {
                      "id": "body",
                      "component": "Column",
                      "children": [
                        "inner"
                      ]
                    },
                    {
                      "id": "inner",
                      "component": "Card",
                      "child": "label",
                      "backgroundColor": "#245D4C"
                    },
                    {
                      "id": "label",
                      "component": "Text",
                      "text": "Nested Card shadow",
                      "color": "#FFFFFF"
                    }
                  ]
                }
              }
            ]
            """#
        let messages = try XCTUnwrap(JSONSerialization.jsonObject(with: Data(fixture.utf8)) as? [[String: Any]])
        for message in messages {
            let data = try JSONSerialization.data(withJSONObject: message)
            try engine.applyMessage(String(decoding: data, as: UTF8.self), width: 300)
        }
        await fulfillment(of: [done], timeout: 5)
        let root = try XCTUnwrap(renderer.view(for: "root"))
        let outer = try XCTUnwrap(renderer.view(for: "outer") as? TXNativeCardView)
        let inner = try XCTUnwrap(renderer.view(for: "inner") as? TXNativeCardView)
        XCTAssertFalse(root.clipsToBounds)
        XCTAssertFalse(outer.contentView.clipsToBounds)
        XCTAssertFalse(inner.contentView.clipsToBounds)
        XCTAssertNil(outer.contentView.layer.mask)
        XCTAssertGreaterThan(inner.layer.shadowOpacity, 0)
        XCTAssertEqual(
            inner.contentView.backgroundColor, UIColor(red: 0x24 / 255, green: 0x5d / 255, blue: 0x4c / 255, alpha: 1))
        let image = UIGraphicsImageRenderer(size: host.bounds.size).image { host.layer.render(in: $0.cgContext) }
        let attachment = XCTAttachment(image: image)
        attachment.name = "Styled-A2UI-nested-shadow"
        attachment.lifetime = .keepAlways
        add(attachment)
        done = expectation(description: "remove color restores card default")
        try engine.applyMessage(
            #"{"version":"v0.9.1","updateComponents":{"surfaceId":"shadow","components":[{"id":"inner","component":"Card","child":"label"}]}}"#,
            width: 300)
        await fulfillment(of: [done], timeout: 5)
        XCTAssertTrue(renderer.view(for: "inner") === inner)
        XCTAssertEqual(inner.contentView.backgroundColor, .white)
        XCTAssertFalse(outer.contentView.clipsToBounds)
    }

    @MainActor
    private func mountA2UI(_ engine: TXA2UIEngine) throws {
        try engine.applyMessage(a2uiCreate, width: 300)
        try engine.applyMessage(a2uiData, width: 300)
        try engine.applyMessage(a2uiComponents, width: 300)
    }

    @MainActor
    func testA2UITypedUIKitReuseActionsAndRecreation() async throws {
        let engine = TXA2UIEngine()
        let host = UIView()
        let loader = RendererImageLoader()
        var renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: loader)
        defer {
            engine.close()
            renderer.close()
        }
        engine.onSnapshot = { _ in XCTFail("A2UI emitted compatibility snapshot") }
        engine.onError = { XCTFail($0) }
        engine.onDeleted = { renderer.close() }
        var done = expectation(description: "initial mount")
        var received: [TXRenderOperation] = []
        engine.onBatch = { operations in
            received.append(contentsOf: operations)
            try renderer.apply(operations)
            done.fulfill()
        }
        try mountA2UI(engine)
        await fulfillment(of: [done], timeout: 5)
        let title = try XCTUnwrap(renderer.view(for: "title"))
        let button = try XCTUnwrap(renderer.view(for: "button") as? UIButton)
        XCTAssertTrue(button.isEnabled)
        XCTAssertTrue(title.superview === renderer.view(for: "root"))
        XCTAssertGreaterThan(renderer.size.height, 0)
        XCTAssertEqual(renderer.size.width, 300)
        received.removeAll()
        done = expectation(description: "updated title")
        try engine.applyMessage(
            #"{"version":"v0.9.1","updateDataModel":{"surfaceId":"ios","path":"/","value":{"title":"updated","clicks":2}}}"#,
            width: 300)
        await fulfillment(of: [done], timeout: 5)
        XCTAssertTrue(renderer.view(for: "title") === title)
        XCTAssertTrue(renderer.view(for: "button") === button)
        XCTAssertEqual(title.accessibilityLabel, "updated")
        XCTAssertFalse(
            received.contains {
                if case .create = $0 { return true }
                return false
            })
        var actions: [String] = []
        engine.onAction = { actions.append($0) }
        button.sendActions(for: .touchUpInside)
        let event = try XCTUnwrap(
            JSONSerialization.jsonObject(with: Data(try XCTUnwrap(actions.first).utf8)) as? [String: Any])
        let body = try XCTUnwrap(event["action"] as? [String: Any])
        XCTAssertEqual((body["context"] as? [String: Int])?["clicks"], 2)
        XCTAssertEqual(body["sourceComponentId"] as? String, "button")
        XCTAssertNotNil(body["timestamp"])
        done = expectation(description: "reorder")
        try engine.applyMessage(
            #"{"version":"v0.9.1","updateComponents":{"surfaceId":"ios","components":[{"id":"root","component":"Column","children":["button","title"]}]}}"#,
            width: 300)
        await fulfillment(of: [done], timeout: 5)
        XCTAssertTrue(renderer.view(for: "root")?.subviews.first === button)
        XCTAssertTrue(renderer.view(for: "title") === title)
        try engine.applyMessage(a2uiDelete, width: 300)
        XCTAssertTrue(host.subviews.isEmpty)
        XCTAssertThrowsError(try engine.action(for: "button"))
        renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: loader)
        done = expectation(description: "recreated surface")
        try mountA2UI(engine)
        await fulfillment(of: [done], timeout: 5)
        XCTAssertFalse(renderer.view(for: "button") === button)
        button.sendActions(for: .touchUpInside)
        XCTAssertEqual(actions.count, 1, "Detached previous Surface button must not send a new action")
        (renderer.view(for: "button") as? UIButton)?.sendActions(for: .touchUpInside)
        XCTAssertEqual(actions.count, 2)
    }

    @MainActor
    func testA2UIDeleteResetAndCloseDiscardInFlightWork() async throws {
        let engine = TXA2UIEngine()
        let host = UIView()
        let loader = RendererImageLoader()
        var renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: loader)
        defer {
            engine.close()
            renderer.close()
        }
        engine.onError = { XCTFail($0) }
        var deleted = 0
        engine.onDeleted = {
            renderer.close()
            deleted += 1
        }
        let unexpected = expectation(description: "removed surface callback")
        unexpected.isInverted = true
        engine.onBatch = { _ in unexpected.fulfill() }
        try mountA2UI(engine)
        try engine.applyMessage(a2uiDelete, width: 300)
        await fulfillment(of: [unexpected], timeout: 0.2)
        XCTAssertEqual(deleted, 1)
        renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: loader)
        let resetUnexpected = expectation(description: "reset surface callback")
        resetUnexpected.isInverted = true
        engine.onBatch = { _ in resetUnexpected.fulfill() }
        try mountA2UI(engine)
        engine.reset()
        await fulfillment(of: [resetUnexpected], timeout: 0.2)
        XCTAssertEqual(deleted, 2)
        XCTAssertTrue(host.subviews.isEmpty)
        renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: loader)
        let ready = expectation(description: "mount after reset")
        engine.onBatch = { operations in
            try renderer.apply(operations)
            ready.fulfill()
        }
        try mountA2UI(engine)
        await fulfillment(of: [ready], timeout: 5)
        XCTAssertEqual(renderer.view(for: "title")?.accessibilityLabel, "initial")
        let closeUnexpected = expectation(description: "closed surface callback")
        closeUnexpected.isInverted = true
        engine.onBatch = { _ in closeUnexpected.fulfill() }
        engine.resize(200)
        engine.close()
        renderer.close()
        XCTAssertThrowsError(try engine.applyMessage(a2uiCreate, width: 300))
        XCTAssertThrowsError(try engine.action(for: "button"))
        await fulfillment(of: [closeUnexpected], timeout: 0.2)
    }

    @MainActor
    func testA2UIConsumerFailureClosesEntryPoint() async throws {
        let engine = TXA2UIEngine()
        defer { engine.close() }
        let failed = expectation(description: "consumer failed")
        engine.onBatch = { _ in throw NSError(domain: "A2UIConsumer", code: 1) }
        engine.onError = { _ in failed.fulfill() }
        try mountA2UI(engine)
        await fulfillment(of: [failed], timeout: 5)
        XCTAssertThrowsError(try engine.applyMessage(a2uiData, width: 300))
        XCTAssertThrowsError(try engine.action(for: "button"))
    }

    @MainActor
    func testTypedShellHierarchyReuseAndEvent() async throws {
        let engine = TXTemplateEngine()
        let host = UIView()
        let loader = RendererImageLoader()
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: loader)
        defer {
            engine.close()
            renderer.close()
        }
        engine.onError = { XCTFail($0) }
        engine.onSnapshot = { _ in XCTFail("Typed engine emitted snapshot") }
        func commit(_ action: () -> Void) async {
            let done = expectation(description: "typed commit")
            engine.onBatch = { operations in
                try renderer.apply(operations)
                done.fulfill()
            }
            action()
            await fulfillment(of: [done], timeout: 5)
        }
        let input = #"""
            {"template":{"root":{"id":"root","type":"Column","style":{"padding":10},"children":[
            {"id":"title","type":"Text","props":{"text":"${data.title}"}},
            {"id":"button","type":"Button","props":{"text":"Go"},"events":{"press":{"action":"set","params":{"title":"clicked"}}}},
            {"id":"list","type":"List","props":{"items":"${data.items}"},"template":{"id":"label","type":"Text","props":{"text":"${item.text}"}}}
            ]}},"data":{"title":"initial","items":[{"id":"a","text":"A"},{"id":"b","text":"B"}]}}
            """#
        await commit { engine.load(input, width: 300) }
        let first = try XCTUnwrap(renderer.view(for: "list/a/label"))
        let second = try XCTUnwrap(renderer.view(for: "list/b/label"))
        let list = try XCTUnwrap(renderer.view(for: "list"))
        let oldButton = try XCTUnwrap(renderer.view(for: "button") as? UIButton)
        XCTAssertTrue(first.superview === list)
        XCTAssertTrue(list.superview === renderer.view(for: "root"))
        XCTAssertTrue(list.superview?.superview === host)
        XCTAssertEqual(renderer.view(for: "title")?.frame.minX, 10)
        XCTAssertEqual(first.frame.minX, 0)
        await commit { engine.updateData(#"{"items":[{"id":"b","text":"B"},{"id":"a","text":"A2"}]}"#) }
        XCTAssertTrue(renderer.view(for: "list/a/label") === first)
        XCTAssertTrue(list.subviews.first === second)
        XCTAssertEqual(first.accessibilityLabel, "A2")
        await commit { (renderer.view(for: "button") as? UIButton)?.sendActions(for: .touchUpInside) }
        XCTAssertEqual(renderer.view(for: "title")?.accessibilityLabel, "clicked")
        await commit { engine.updateData(#"{"items":[{"id":"b","text":"B"}]}"#) }
        XCTAssertNil(renderer.view(for: "list/a/label"))
        XCTAssertNil(first.superview)
        await commit { engine.updateData(#"{"items":[{"id":"a","text":"new"},{"id":"b","text":"B"}]}"#) }
        XCTAssertFalse(renderer.view(for: "list/a/label") === first)
        XCTAssertTrue(renderer.view(for: "list/b/label") === second)
        await commit {
            engine.load(
                #"{"template":{"root":{"id":"root","type":"Text","props":{"text":"replacement"}}},"data":{}}"#,
                width: 300)
        }
        XCTAssertEqual(host.subviews.count, 1)
        XCTAssertTrue(host.subviews.first === renderer.view(for: "root"))
        XCTAssertNil(renderer.view(for: "list"))
        XCTAssertNil(second.superview)
        await commit { engine.load(input, width: 300) }
        XCTAssertFalse(renderer.view(for: "button") === oldButton)
        let stale = expectation(description: "old View must not dispatch new handle")
        stale.isInverted = true
        engine.onBatch = { _ in stale.fulfill() }
        oldButton.sendActions(for: .touchUpInside)
        await fulfillment(of: [stale], timeout: 0.2)
        renderer.close()
        XCTAssertTrue(host.subviews.isEmpty)
    }

    @MainActor
    func testNullClearCustomAndImageLifetime() throws {
        let engine = TXTemplateEngine()
        let host = UIView()
        let loader = RendererImageLoader()
        let registry = TXNativeComponentRegistry()
        var initialLabel: String?
        var updatedLabel: String?
        try registry.registerCatalog(
            "CatalogBadge", with: engine,
            factory: .init(
                create: { node in
                    if case .catalogBadge(let props)? = node.catalogProps { initialLabel = props.label }
                    return UIView()
                },
                update: { _, node in
                    if case .catalogBadge(let props)? = node.catalogProps { updatedLabel = props.label }
                }))
        try registry.registerCatalog(
            "CatalogContainer", with: engine,
            factory: .init(create: { _ in UIView() }, update: { _, _ in }))
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: loader, components: registry)
        defer {
            engine.close()
            renderer.close()
        }
        try renderer.apply([
            .create("root", "CatalogContainer"), .create("image", "Image"),
            .property("image", .props, "url", .string("https://example.test/image")),
            .create("badge", "CatalogBadge"), .property("badge", .props, "label", .string("ready")),
            .insert("root", "image", 0), .insert("root", "badge", 1), .root("root"),
            .layout("image", CGRect(x: 5, y: 5, width: 20, height: 20)),
        ])
        XCTAssertEqual(initialLabel, "ready")
        XCTAssertEqual(renderer.view(for: "root")?.subviews.count, 2)
        try renderer.apply([.property("badge", .props, "label", .string("updated"))])
        XCTAssertEqual(updatedLabel, "updated")
        XCTAssertEqual(loader.requests.count, 1)
        let image = try XCTUnwrap(renderer.view(for: "image") as? TXNativeImageView)
        try renderer.apply([.remove("root", "image"), .insert("root", "image", 1)])
        image.didMoveToWindow()  // Detached renderer-owned images retain their request.
        XCTAssertFalse(loader.requests[0].cancelled)
        XCTAssertTrue(renderer.view(for: "image") === image)
        let decoded = try JSONDecoder().decode(
            [TXRenderOperation].self,
            from: Data(
                #"[{"op":"property","id":"badge","domain":"props","name":"label","remove":false,"value":null}]"#.utf8))
        try renderer.apply(decoded)
        if case .null? = renderer.resolvedNode("badge")?.props?["label"] {} else { XCTFail("Null became removal") }
        try renderer.apply([.property("badge", .props, "label", nil), .remove("root", "image"), .delete("image")])
        XCTAssertNil(renderer.resolvedNode("badge")?.props?["label"])
        XCTAssertTrue(loader.requests[0].cancelled)
        loader.completions[0](UIImage())
        XCTAssertNil(image.image)
    }

    @MainActor
    func testConsumerFailureClosesStream() async {
        let engine = TXTemplateEngine()
        let failed = expectation(description: "consumer error")
        let unexpected = expectation(description: "callback after failure")
        unexpected.isInverted = true
        engine.onBatch = { _ in throw NSError(domain: "test", code: 1) }
        engine.onError = { _ in failed.fulfill() }
        engine.load(#"{"template":{"root":{"id":"root","type":"View"}},"data":{}}"#, width: 300)
        await fulfillment(of: [failed], timeout: 5)
        engine.onBatch = { _ in unexpected.fulfill() }
        engine.resize(200)
        await fulfillment(of: [unexpected], timeout: 0.2)
        engine.close()
    }

    @MainActor
    func testNestedPressTargetAndSiblingIsolation() async throws {
        let engine = TXTemplateEngine()
        let host = UIView()
        let loader = RendererImageLoader()
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: loader)
        defer {
            engine.close()
            renderer.close()
        }
        engine.onError = { XCTFail($0) }
        let url = try XCTUnwrap(Bundle.main.url(forResource: "nested-events", withExtension: "json"))
        let instance = try String(contentsOf: url, encoding: .utf8)
        func commit(_ action: () -> Void) async {
            let done = expectation(description: "nested event commit")
            engine.onBatch = { operations in
                try renderer.apply(operations)
                done.fulfill()
            }
            action()
            await fulfillment(of: [done], timeout: 5)
        }
        func label(_ id: String) -> String? { renderer.view(for: id)?.accessibilityLabel }
        func tap(_ id: String) {
            guard let gesture = renderer.view(for: id)?.gestureRecognizers?.first else {
                XCTFail("Missing recognizer: \(id)")
                return
            }
            _ = (gesture.delegate as? NSObject)?.perform(NSSelectorFromString("handleTap:"), with: gesture)
        }
        await commit { engine.load(instance, width: 300) }
        await commit { (renderer.view(for: "inner-button") as? UIButton)?.sendActions(for: .touchUpInside) }
        XCTAssertEqual(label("button-label"), "yes")
        XCTAssertEqual(label("capture-label"), "yes")
        for id in ["root-label", "first-label", "middle-label", "image-label", "second-label"] {
            XCTAssertEqual(label(id), "no", "\(id) received intercepted click")
        }
        await commit { engine.load(instance, width: 300) }
        await commit { tap("inner-image") }
        for id in ["root-label", "capture-label", "first-label", "middle-label", "image-label"] {
            XCTAssertEqual(label(id), "yes", "\(id) missed image click")
        }
        XCTAssertEqual(label("button-label"), "no")
        XCTAssertEqual(label("second-label"), "no")
        await commit { engine.load(instance, width: 300) }
        await commit { tap("second") }
        XCTAssertEqual(label("second-label"), "yes")
        XCTAssertEqual(label("root-label"), "yes")
        for id in ["first-label", "middle-label", "button-label", "image-label"] {
            XCTAssertEqual(label(id), "no", "\(id) received sibling click")
        }
    }

    @MainActor
    func testOverlappingSiblingHitTestUsesTopmostTarget() async throws {
        let engine = TXTemplateEngine()
        let host = UIView()
        let loader = RendererImageLoader()
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: loader)
        defer {
            engine.close()
            renderer.close()
        }
        engine.onError = { XCTFail($0) }
        let url = try XCTUnwrap(Bundle.main.url(forResource: "nested-events", withExtension: "json"))
        let instance = try String(contentsOf: url, encoding: .utf8)
        func commit(_ action: () -> Void) async {
            let done = expectation(description: "overlap event commit")
            engine.onBatch = { operations in
                try renderer.apply(operations)
                done.fulfill()
            }
            action()
            await fulfillment(of: [done], timeout: 5)
        }
        func label(_ id: String) -> String? { renderer.view(for: id)?.accessibilityLabel }
        await commit { engine.load(instance, width: 300) }
        let root = try XCTUnwrap(renderer.view(for: "root"))
        let button = try XCTUnwrap(renderer.view(for: "inner-button") as? UIButton)
        let sibling = try XCTUnwrap(renderer.view(for: "second"))
        let buttonFrame = button.convert(button.bounds, to: root)
        XCTAssertGreaterThan(buttonFrame.width, 40)
        sibling.frame = CGRect(
            x: buttonFrame.midX, y: buttonFrame.minY,
            width: buttonFrame.width / 2, height: buttonFrame.height)
        let covered = CGPoint(x: buttonFrame.maxX - 10, y: buttonFrame.midY)
        let exposed = CGPoint(x: buttonFrame.minX + 10, y: buttonFrame.midY)
        XCTAssertTrue(root.hitTest(covered, with: nil) === sibling)
        XCTAssertTrue(root.hitTest(exposed, with: nil) === button)
        let siblingTap = try XCTUnwrap(sibling.gestureRecognizers?.first)
        await commit {
            _ = (siblingTap.delegate as? NSObject)?.perform(NSSelectorFromString("handleTap:"), with: siblingTap)
        }
        XCTAssertEqual(label("second-label"), "yes")
        XCTAssertEqual(label("root-label"), "yes")
        XCTAssertEqual(label("capture-label"), "yes")
        for id in ["first-label", "middle-label", "button-label", "image-label"] {
            XCTAssertEqual(label(id), "no", "\(id) received overlapping sibling click")
        }
        await commit { engine.load(instance, width: 300) }
        let currentRoot = try XCTUnwrap(renderer.view(for: "root"))
        let currentButton = try XCTUnwrap(renderer.view(for: "inner-button") as? UIButton)
        let currentSibling = try XCTUnwrap(renderer.view(for: "second"))
        let currentFrame = currentButton.convert(currentButton.bounds, to: currentRoot)
        currentSibling.frame = CGRect(
            x: currentFrame.midX, y: currentFrame.minY,
            width: currentFrame.width / 2, height: currentFrame.height)
        XCTAssertTrue(
            currentRoot.hitTest(CGPoint(x: currentFrame.minX + 10, y: currentFrame.midY), with: nil) === currentButton)
        await commit { currentButton.sendActions(for: .touchUpInside) }
        XCTAssertEqual(label("button-label"), "yes")
        XCTAssertEqual(label("capture-label"), "yes")
        for id in ["root-label", "first-label", "middle-label", "second-label"] {
            XCTAssertEqual(label(id), "no", "\(id) received intercepted button click")
        }
    }

    @MainActor
    func testImageLoadAndErrorEventsIgnoreStaleCompletions() async throws {
        let engine = TXTemplateEngine()
        let host = UIView()
        let loader = RendererImageLoader()
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: loader)
        defer {
            engine.close()
            renderer.close()
        }
        engine.onError = { XCTFail($0) }
        func commit(_ action: () -> Void) async {
            let done = expectation(description: "image event commit")
            engine.onBatch = { operations in
                try renderer.apply(operations)
                done.fulfill()
            }
            action()
            await fulfillment(of: [done], timeout: 5)
        }
        let instance =
            #"{"template":{"root":{"id":"root","type":"View","children":[{"id":"image","type":"Image","props":{"src":"${data.url}"},"style":{"width":80,"height":60},"events":{"load":{"action":"set","params":{"status":"loaded"}},"error":{"action":"set","params":{"status":"failed"}}}},{"id":"status","type":"Text","props":{"text":"${data.status}"}}]}},"data":{"url":"https://example.com/a.png","status":"pending"}}"#
        await commit { engine.load(instance, width: 300) }
        XCTAssertEqual(loader.completions.count, 1)
        await commit { loader.completions[0](UIImage()) }
        XCTAssertEqual(renderer.view(for: "status")?.accessibilityLabel, "loaded")
        await commit { engine.updateData(#"{"url":"https://example.com/b.png","status":"pending"}"#) }
        XCTAssertEqual(loader.completions.count, 2)
        loader.completions[0](nil)
        XCTAssertEqual(renderer.view(for: "status")?.accessibilityLabel, "pending")
        await commit { loader.completions[1](nil) }
        XCTAssertEqual(renderer.view(for: "status")?.accessibilityLabel, "failed")
    }
}

extension NativeRendererTests {
    @MainActor
    func testRecycledTextViewStartsWithFreshContentAppearanceAndEvents() throws {
        let engine = TXTemplateEngine()
        let renderer = TXNativeRenderer(host: UIView(), engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        let frame = CGRect(x: 2, y: 3, width: 150, height: 48)
        try renderer.apply([
            .create("old", "Text"), .root("old"), .layout("old", frame),
            .property("old", .props, "text", .string("Old text")),
            .property("old", .style, "backgroundColor", .string("#112233")),
            .property("old", .style, "borderRadius", .number(8)),
            .property("old", .style, "borderWidth", .number(3)),
            .property("old", .style, "borderStyle", .string("solid")),
            .property("old", .style, "opacity", .number(0.5)), .event("old", "oldAction"),
        ])
        let old = try XCTUnwrap(renderer.view(for: "old"))
        XCTAssertEqual(old.accessibilityLabel, "Old text")
        XCTAssertEqual(old.gestureRecognizers?.count, 1)
        XCTAssertEqual(old.layer.cornerRadius, 8)
        old.transform = CGAffineTransform(scaleX: 2, y: 2)
        old.addSubview(UIView())
        try renderer.apply([.delete("old"), .create("new", "Text"), .root("new")])
        let new = try XCTUnwrap(renderer.view(for: "new"))
        XCTAssertTrue(old === new)
        XCTAssertEqual(new.accessibilityIdentifier, "new")
        XCTAssertEqual(new.accessibilityLabel, "")
        XCTAssertEqual(new.frame, .zero)
        XCTAssertEqual(new.transform, .identity)
        XCTAssertTrue(new.gestureRecognizers?.isEmpty ?? true)
        XCTAssertTrue(new.subviews.isEmpty)
        XCTAssertEqual(new.layer.opacity, 1)
        XCTAssertEqual(new.layer.cornerRadius, 0)
        XCTAssertEqual(new.layer.borderWidth, 0)
        XCTAssertNil(new.layer.mask)
        XCTAssertTrue(new.layer.sublayers?.isEmpty ?? true)
        XCTAssertEqual(new.backgroundColor, .clear)
        try renderer.apply([.delete("new")])
        NotificationCenter.default.post(name: UIApplication.didReceiveMemoryWarningNotification, object: nil)
        try renderer.apply([.create("afterWarning", "Text"), .root("afterWarning")])
        XCTAssertFalse(renderer.view(for: "afterWarning") === new)
    }

    @MainActor
    func testDirtyTrackingRecoversAfterFailedBatchAndIDReuse() throws {
        let engine = TXTemplateEngine()
        let renderer = TXNativeRenderer(host: UIView(), engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        try renderer.apply([.create("title", "Text"), .root("title")])
        XCTAssertThrowsError(
            try renderer.apply([.property("title", .props, "text", .string("pending")), .delete("missing")]))
        try renderer.apply([.property("title", .props, "text", .string("updated"))])
        XCTAssertEqual(renderer.view(for: "title")?.accessibilityLabel, "updated")
        try renderer.apply([
            .property("title", .props, "text", .string("discarded")), .delete("title"),
            .create("title", "Text"), .root("title"), .property("title", .props, "text", .string("replacement")),
        ])
        XCTAssertEqual(renderer.view(for: "title")?.accessibilityLabel, "replacement")
    }

    @MainActor
    func testBorrowedUIKitBatchMatchesOwnedBatch() async throws {
        let frame = CGRect(x: 0, y: 0, width: 320, height: 180)
        let native = TXView(frame: frame, imageLoader: RendererImageLoader())
        let engine = TXTemplateEngine()
        let owned = TXNativeRenderer(host: UIView(frame: frame), engine: engine, imageLoader: RendererImageLoader())
        defer {
            native.close()
            owned.close()
            engine.close()
        }
        let source = #"""
            {"template":{"root":{"id":"root","type":"Card","children":[{"id":"label","type":"Text",
            "props":{"text":"${data.label}"},"style":{"fontSize":21,"opacity":0.6,"backgroundColor":"#112233",
            "borderRadius":5}}]}},"data":{"label":"Before"}}
            """#
        for initial in [true, false] {
            let direct = expectation(description: "borrowed")
            let array = expectation(description: "owned")
            native.onError = { XCTFail($0) }
            engine.onError = { XCTFail($0) }
            native.onRendered = { _ in direct.fulfill() }
            engine.onBatch = { ops in
                try owned.apply(ops)
                array.fulfill()
            }
            if initial {
                native.loadTemplate(source)
                engine.load(source, width: frame.width)
            } else {
                native.updateData(#"{"label":"After"}"#)
                engine.updateData(#"{"label":"After"}"#)
            }
            await fulfillment(of: [direct, array], timeout: 5)
            XCTAssertEqual(native.renderedSize, owned.size)
            for id in ["root", "label"] {
                let a = try XCTUnwrap(native.view(for: id))
                let b = try XCTUnwrap(owned.view(for: id))
                XCTAssertEqual(a.frame, b.frame)
                XCTAssertEqual(a.accessibilityLabel, b.accessibilityLabel)
                XCTAssertEqual(a.backgroundColor, b.backgroundColor)
                XCTAssertEqual(a.layer.opacity, b.layer.opacity)
                XCTAssertEqual(a.layer.cornerRadius, b.layer.cornerRadius)
            }
        }
    }

    private var jumpFixture: String {
        let rows = (0..<240).map { #"{"key":"\#($0)","type":"text"}"# }.joined(separator: ",")
        return #"""
            {"template":{"components":{"Cell":{"props":{},"root":{"id":"root","type":"Text","props":{"text":"Row"},"style":{"height":44}}}},
            "root":{"id":"feed","type":"List","props":{"items":"${data.rows}"},"style":{"height":240},
            "cells":{"text":{"component":"Cell","props":{}}}}},"data":{"rows":[\#(rows)]}}
            """#
    }

    @MainActor
    func testFirstJumpPastSevenRowsFlushesReadyWindowImmediately() async throws {
        let engine = TXTemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 320, height: 240))
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            engine.close()
            renderer.close()
        }
        let mounted = expectation(description: "initial window")
        engine.onError = { XCTFail($0) }
        engine.onBatch = { ops in
            try renderer.apply(ops)
            mounted.fulfill()
        }
        engine.load(jumpFixture, width: 320)
        await fulfillment(of: [mounted], timeout: 5)
        let list = try XCTUnwrap(renderer.view(for: "feed") as? UICollectionView)
        XCTAssertNotNil(renderer.resolvedNode("feed/6/text/cell/root"))
        XCTAssertNil(renderer.resolvedNode("feed/8/text/cell/root"))
        let before = engine.urgentWindowFlushCount
        let updated = expectation(description: "visible row bound by urgent commit")
        engine.onBatch = { ops in
            try renderer.apply(ops)
            if renderer.view(for: "feed/8/text/cell/root")?.superview != nil { updated.fulfill() }
        }
        list.setContentOffset(CGPoint(x: 0, y: 8 * 44), animated: false)
        list.layoutIfNeeded()
        list.delegate?.scrollViewDidScroll?(list)
        await fulfillment(of: [updated], timeout: 5)
        XCTAssertGreaterThan(engine.urgentWindowFlushCount, before)
    }

    @MainActor
    func testColdJumpLatencyOnBorrowedUIKitPath() async throws {
        let source = jumpFixture
        let scene = try XCTUnwrap(UIApplication.shared.connectedScenes.compactMap { $0 as? UIWindowScene }.first)
        let controller = UIViewController()
        let window = UIWindow(windowScene: scene)
        window.rootViewController = controller
        window.isHidden = false
        defer { window.isHidden = true }
        var samples: [Double] = []
        for _ in 0..<25 {
            let view = TXView(frame: CGRect(x: 0, y: 0, width: 320, height: 240), imageLoader: RendererImageLoader())
            controller.view.addSubview(view)
            defer {
                view.close()
                view.removeFromSuperview()
            }
            view.onError = { XCTFail($0) }
            let mount = expectation(description: "first seven rows")
            view.onRendered = { _ in mount.fulfill() }
            view.loadTemplate(source)
            await fulfillment(of: [mount], timeout: 5)
            let list = try XCTUnwrap(view.view(for: "feed") as? UICollectionView)
            XCTAssertNil(view.view(for: "feed/8/text/cell/root"))
            let bound = expectation(description: "jump destination has content")
            var elapsed: Double?
            let start = CACurrentMediaTime()
            view.onRendered = { _ in
                guard elapsed == nil,
                    let cell = list.cellForItem(at: IndexPath(item: 8, section: 0)),
                    let row = view.view(for: "feed/8/text/cell/root"),
                    row.isDescendant(of: cell.contentView)
                else { return }
                elapsed = (CACurrentMediaTime() - start) * 1000
                bound.fulfill()
            }
            list.setContentOffset(CGPoint(x: 0, y: 8 * 44), animated: false)
            list.layoutIfNeeded()
            await fulfillment(of: [bound], timeout: 5)
            samples.append(try XCTUnwrap(elapsed))
            list.setContentOffset(.zero, animated: false)
            list.layoutIfNeeded()
        }
        samples.sort()
        // Wall time includes Core and UIKit. The scheduler assertion in the
        // adjacent test checks frame bypass independently of simulator load.
        print("TX cold jump (25 samples): P50=\(samples[12]) ms, P95=\(samples[23]) ms")
    }
}
