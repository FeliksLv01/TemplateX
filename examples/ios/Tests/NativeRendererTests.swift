import TemplateXApple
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
    func testListImageCompletionAfterWindowRecycleIsIgnored() async throws {
        let engine = TXAsyncDocumentEngine()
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
            collection.dataSource?.collectionView(collection, cellForItemAt: IndexPath(item: 0, section: 0)))
        let image = try XCTUnwrap(renderer.view(for: "feed/0/photo/cell/image") as? TXNativeImageView)
        XCTAssertEqual(loader.requests.count, 1)
        collection.delegate?.collectionView?(
            collection, didEndDisplaying: firstCell, forItemAt: IndexPath(item: 0, section: 0))
        _ = try XCTUnwrap(
            collection.dataSource?.collectionView(collection, cellForItemAt: IndexPath(item: 0, section: 0)))
        XCTAssertTrue(renderer.view(for: "feed/0/photo/cell/image") === image)
        XCTAssertEqual(loader.requests.count, 1)
        let recycled = expectation(description: "first image cell leaves Core window")
        var recycledSeen = false
        engine.onBatch = { operations in
            try renderer.apply(operations)
            if !recycledSeen, renderer.resolvedNode("feed/0/photo/cell/image") == nil {
                recycledSeen = true
                recycled.fulfill()
            }
        }
        engine.setListWindow("feed", first: 16, count: 8)
        await fulfillment(of: [recycled], timeout: 5)
        XCTAssertTrue(loader.requests[0].cancelled)
        loader.completions[0](UIImage(systemName: "photo"))
        XCTAssertNil(image.image)
        XCTAssertNil(renderer.view(for: "feed/0/photo/cell/image"))
    }

    @MainActor
    func testRichListImageNestedViewsAndCellButton() async throws {
        let engine = TXAsyncDocumentEngine()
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
            collection.dataSource?.collectionView(collection, cellForItemAt: IndexPath(item: 0, section: 0)))
        XCTAssertNotNil(renderer.view(for: "feed/0/photo/cell/header"))
        XCTAssertNotNil(renderer.view(for: "feed/0/photo/cell/image-frame"))
        let image = try XCTUnwrap(renderer.view(for: "feed/0/photo/cell/image") as? TXNativeImageView)
        XCTAssertEqual(loader.requests.count, 1)
        loader.completions[0](UIImage(systemName: "photo"))
        XCTAssertNotNil(image.image)
        let selected = expectation(description: "cell press reaches document state")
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
        let engine = TXAsyncDocumentEngine()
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
        XCTAssertNil(renderer.resolvedNode("feed/0/photo/cell/root"))
    }

    @MainActor
    func testVirtualListMovesCoreWindowAndResetsOnReload() async throws {
        let engine = TXAsyncDocumentEngine()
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
            if !initialSeen, renderer.resolvedNode("feed/0/title/cell/root") != nil {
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
        _ = try XCTUnwrap(collection.dataSource?.collectionView(collection, cellForItemAt: first))
        XCTAssertNotNil(renderer.view(for: "feed/0/title/cell/root"))
        let moved = expectation(description: "far cell window")
        engine.onBatch = { operations in
            try renderer.apply(operations)
            if renderer.resolvedNode("feed/40/title/cell/root") != nil { moved.fulfill() }
        }
        engine.setListWindow("feed", first: 40, count: 16)
        await fulfillment(of: [moved], timeout: 5)
        XCTAssertNil(renderer.resolvedNode("feed/0/title/cell/root"))
        _ = try XCTUnwrap(
            collection.dataSource?.collectionView(collection, cellForItemAt: IndexPath(item: 40, section: 0)))
        XCTAssertNotNil(renderer.view(for: "feed/40/title/cell/root"))
        let reloaded = expectation(description: "reload resets visible window")
        engine.onBatch = { operations in
            try renderer.apply(operations)
            if renderer.resolvedNode("feed/0/title/cell/root") != nil { reloaded.fulfill() }
        }
        engine.load(source, width: 200)
        await fulfillment(of: [reloaded], timeout: 5)
        XCTAssertNil(renderer.resolvedNode("feed/40/title/cell/root"))
    }

    @MainActor
    func testVirtualListCreatesVisibleCellsAndPrefetchesNearbyCells() async throws {
        let engine = TXAsyncDocumentEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 200, height: 120))
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: RendererImageLoader())
        defer {
            renderer.close()
            engine.close()
        }
        var operations: [TXRenderOperation] = [
            .create("list", "List"),
            .property("list", .props, "virtualList", .boolean(true)),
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
        prefetch.collectionView(collection, prefetchItemsAt: [IndexPath(item: 10, section: 0)])
        let preloaded = expectation(description: "next main frame preloads cell")
        DispatchQueue.main.async { preloaded.fulfill() }
        await fulfillment(of: [preloaded], timeout: 5)
        XCTAssertNotNil(renderer.view(for: "list/10/title/cell/root"))
        prefetch.collectionView?(collection, cancelPrefetchingForItemsAt: [IndexPath(item: 10, section: 0)])
        XCTAssertNotNil(renderer.view(for: "list/10/title/cell/root"))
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
        let engine = TXAsyncDocumentEngine()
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
    func testBorderSidesAndIndependentCornerRadius() async throws {
        let engine = TXAsyncDocumentEngine()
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
        let engine = TXAsyncDocumentEngine()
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
        let engine = TXAsyncDocumentEngine()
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
    private func mountA2UI(_ engine: TXA2UIDocumentEngine) throws {
        try engine.applyMessage(a2uiCreate, width: 300)
        try engine.applyMessage(a2uiData, width: 300)
        try engine.applyMessage(a2uiComponents, width: 300)
    }

    @MainActor
    func testA2UITypedUIKitReuseActionsAndRecreation() async throws {
        let engine = TXA2UIDocumentEngine()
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
        let engine = TXA2UIDocumentEngine()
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
        let engine = TXA2UIDocumentEngine()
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
        let engine = TXAsyncDocumentEngine()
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
        let engine = TXAsyncDocumentEngine()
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
        let engine = TXAsyncDocumentEngine()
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
        let engine = TXAsyncDocumentEngine()
        let host = UIView()
        let loader = RendererImageLoader()
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: loader)
        defer {
            engine.close()
            renderer.close()
        }
        engine.onError = { XCTFail($0) }
        let url = try XCTUnwrap(Bundle.main.url(forResource: "nested-events", withExtension: "json"))
        let document = try String(contentsOf: url, encoding: .utf8)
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
        await commit { engine.load(document, width: 300) }
        await commit { (renderer.view(for: "inner-button") as? UIButton)?.sendActions(for: .touchUpInside) }
        XCTAssertEqual(label("button-label"), "yes")
        XCTAssertEqual(label("capture-label"), "yes")
        for id in ["root-label", "first-label", "middle-label", "image-label", "second-label"] {
            XCTAssertEqual(label(id), "no", "\(id) received intercepted click")
        }
        await commit { engine.load(document, width: 300) }
        await commit { tap("inner-image") }
        for id in ["root-label", "capture-label", "first-label", "middle-label", "image-label"] {
            XCTAssertEqual(label(id), "yes", "\(id) missed image click")
        }
        XCTAssertEqual(label("button-label"), "no")
        XCTAssertEqual(label("second-label"), "no")
        await commit { engine.load(document, width: 300) }
        await commit { tap("second") }
        XCTAssertEqual(label("second-label"), "yes")
        XCTAssertEqual(label("root-label"), "yes")
        for id in ["first-label", "middle-label", "button-label", "image-label"] {
            XCTAssertEqual(label(id), "no", "\(id) received sibling click")
        }
    }

    @MainActor
    func testOverlappingSiblingHitTestUsesTopmostTarget() async throws {
        let engine = TXAsyncDocumentEngine()
        let host = UIView()
        let loader = RendererImageLoader()
        let renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: loader)
        defer {
            engine.close()
            renderer.close()
        }
        engine.onError = { XCTFail($0) }
        let url = try XCTUnwrap(Bundle.main.url(forResource: "nested-events", withExtension: "json"))
        let document = try String(contentsOf: url, encoding: .utf8)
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
        await commit { engine.load(document, width: 300) }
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
        await commit { engine.load(document, width: 300) }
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
        let engine = TXAsyncDocumentEngine()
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
        let document =
            #"{"template":{"root":{"id":"root","type":"View","children":[{"id":"image","type":"Image","props":{"src":"${data.url}"},"style":{"width":80,"height":60},"events":{"load":{"action":"set","params":{"status":"loaded"}},"error":{"action":"set","params":{"status":"failed"}}}},{"id":"status","type":"Text","props":{"text":"${data.status}"}}]}},"data":{"url":"https://example.com/a.png","status":"pending"}}"#
        await commit { engine.load(document, width: 300) }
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
