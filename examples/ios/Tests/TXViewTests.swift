import TemplateX
import UIKit
import UIKit.UIGestureRecognizerSubclass
import XCTest

@MainActor
private final class ViewImageLoader: TXImageLoader {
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

private struct ServiceMonitor: TXMonitorService {
    let metric: @Sendable (String, Double) -> Void
    let error: @Sendable (String) -> Void

    func onMetric(name: String, durationMs: Double, tags: [String: String]) { metric(name, durationMs) }
    func onError(domain: String, message: String, context: [String: String]) { error(domain) }
}

final class TXViewTests: XCTestCase {
    @MainActor
    func testHostServicesAndViewOverride() async {
        let center = TXServiceCenter.shared
        defer { center.reset() }
        let global = ViewImageLoader()
        let local = ViewImageLoader()
        center.register(imageLoader: global)
        XCTAssertTrue(center.register(logger: TXConsoleLogService()))
        let load = expectation(description: "Load metrics")
        load.expectedFulfillmentCount = 2
        let update = expectation(description: "Update metric")
        let error = expectation(description: "Render error")
        center.register(
            monitor: ServiceMonitor(
                metric: { name, duration in
                    XCTAssertGreaterThanOrEqual(duration, 0)
                    if name == "template.load" { load.fulfill() } else if name == "template.update" { update.fulfill() }
                },
                error: { domain in
                    XCTAssertEqual(domain, "render")
                    error.fulfill()
                }))
        let frame = CGRect(x: 0, y: 0, width: 240, height: 100)
        let first = TXView(frame: frame)
        let second = TXView(frame: frame, imageLoader: local)
        defer {
            first.close()
            second.close()
        }
        let json =
            #"{"template":{"root":{"id":"image","type":"Image","props":{"src":"${data.url}"},"style":{"height":40}}},"data":{"url":"first"}}"#
        first.updateData("{}")
        await committed(first) { first.loadTemplate(json) }
        await committed(second) { second.loadTemplate(json) }
        await committed(first) { first.updateData(#"{"url":"second"}"#) }
        await fulfillment(of: [load, update, error], timeout: 3)
        XCTAssertEqual(global.requests.count, 2)
        XCTAssertEqual(local.requests.count, 1)
        center.reset()
        XCTAssertNil(center.imageLoader)
        XCTAssertNil(center.logger)
        XCTAssertNil(center.monitor)
    }

    private let source = #"""
        {"template":{"root":{"id":"root","type":"Column","children":[
          {"id":"title","type":"Text","props":{"text":"${data.title}"}},
          {"id":"action","type":"Button","props":{"text":"Change"},
           "events":{"press":{"action":"set","params":{"title":"Tapped"}}}}
        ]}},"data":{"title":"Initial"}}
        """#

    @MainActor
    private func committed(
        _ view: TXView, when ready: @escaping () -> Bool = { true }, _ operation: () -> Void
    ) async {
        let done = expectation(description: "TXView rendered")
        var delivered = false
        view.onRendered = { _ in
            if !delivered && ready() {
                delivered = true
                done.fulfill()
            }
        }
        operation()
        await fulfillment(of: [done], timeout: 5)
        view.onRendered = nil
    }

    @MainActor
    private func prepare(_ json: String, key: String?) async -> Bool {
        await withCheckedContinuation { continuation in
            TXTemplatePrefetcher.prefetch(key: key, json: json, width: 320) {
                continuation.resume(returning: $0)
            }
        }
    }

    @MainActor
    func testRowActionsUseCurrentItemAndDeliverBothGestures() async throws {
        let window = UIWindow(frame: CGRect(x: 0, y: 0, width: 320, height: 160))
        let view = TXView(frame: window.bounds, imageLoader: ViewImageLoader())
        window.addSubview(view)
        window.isHidden = false
        defer {
            view.close()
            window.isHidden = true
        }
        let input = #"""
            {"template":{"root":{"id":"rows","type":"List","props":{"items":"${data.rows}"},
            "template":{"id":"button","type":"Button","props":{"text":"${item.title}"},"events":{
              "press":{"actions":[{"type":"setState","params":{"selected":"${item.title}"}},{"type":"track","params":{"title":"${data.selected}","index":"${index}"}}]},
              "longPress":{"actions":[{"type":"menu","params":{"title":"${item.title}","index":"${index}"}}]}}}}},
            "data":{"rows":[{"id":"a","title":"Old"}]}}
            """#
        let id = "rows/a/button"
        view.onError = { XCTFail($0) }
        await committed(view) { view.loadTemplate(input) }
        await committed(view) { view.updateData(#"{"rows":[{"id":"b","title":"First"},{"id":"a","title":"New"}]}"#) }
        let button = try XCTUnwrap(view.view(for: id) as? UIButton)
        let hold = try XCTUnwrap(button.gestureRecognizers?.compactMap { $0 as? UILongPressGestureRecognizer }.first)
        let delivered = expectation(description: "Ordered action callbacks")
        var calls: [String] = []
        view.onAction = { event in
            XCTAssertTrue(Thread.isMainThread)
            XCTAssertEqual(event.targetID, id)
            let params = try? JSONSerialization.jsonObject(with: Data(event.paramsJSON.utf8)) as? [String: Any]
            XCTAssertEqual(params?["index"] as? Int, 1)
            XCTAssertEqual(params?["title"] as? String, "New")
            calls.append(event.eventType + "." + event.type)
        }
        view.registerActionHandler("menu") { _ in delivered.fulfill() }
        button.sendActions(for: .touchUpInside)
        hold.state = .began
        await fulfillment(of: [delivered], timeout: 5)
        XCTAssertEqual(calls, ["press.track", "longPress.menu"])
    }

    @MainActor
    func testBinaryLoadRenderAndUpdateData() async throws {
        let template = try TXTemplateEngine.compileTemplateToBinary(source)
        XCTAssertEqual(String(decoding: template.prefix(4), as: UTF8.self), "TXB1")
        let view = TXView(frame: CGRect(x: 0, y: 0, width: 320, height: 120), imageLoader: ViewImageLoader())
        defer { view.close() }
        view.onError = { XCTFail($0) }
        await committed(view) { view.loadBinaryTemplate(template, data: #"{"title":"Binary"}"#) }
        let title = try XCTUnwrap(view.view(for: "title"))
        XCTAssertEqual(title.accessibilityLabel, "Binary")
        await committed(view) { view.updateData(#"{"title":"Updated"}"#) }
        XCTAssertEqual(title.accessibilityLabel, "Updated")
    }

    @MainActor
    func testBinaryPrefetchedListEdit() async throws {
        let url = try XCTUnwrap(Bundle.main.url(forResource: "typed-list", withExtension: "json"))
        let raw = try Data(contentsOf: url)
        let template = try TXTemplateEngine.compileTemplateToBinary(String(decoding: raw, as: UTF8.self))
        let envelope = try XCTUnwrap(JSONSerialization.jsonObject(with: raw) as? [String: Any])
        let data = String(
            decoding: try JSONSerialization.data(withJSONObject: XCTUnwrap(envelope["data"])), as: UTF8.self)
        let ready = await withCheckedContinuation { continuation in
            TXTemplatePrefetcher.prefetch(key: "txb-list", template: template, data: data, width: 320) {
                continuation.resume(returning: $0)
            }
        }
        XCTAssertTrue(ready)
        let view = TXView(frame: CGRect(x: 0, y: 0, width: 320, height: 120), imageLoader: ViewImageLoader())
        defer { view.close() }
        view.loadBinaryTemplate(template, data: data, prefetchKey: "txb-list")
        let row = try XCTUnwrap(view.view(for: "feed/a/title/cell/root"))
        XCTAssertEqual(row.accessibilityLabel, "First title")
        await committed(view, when: { row.accessibilityLabel == "Edited" }) {
            view.applyListEdit(#"{"field":"rows","replace":{"key":"a","type":"title","title":"Edited"}}"#)
        }
    }

    @MainActor
    func testPrefetchedCardMountsInlineAndRemainsInteractive() async throws {
        let ready = await prepare(source, key: "card")
        XCTAssertTrue(ready)
        let view = TXView(frame: CGRect(x: 0, y: 0, width: 320, height: 300), imageLoader: ViewImageLoader())
        defer { view.close() }
        view.loadTemplate(source, prefetchKey: "card")
        let title = try XCTUnwrap(view.view(for: "title"))
        XCTAssertEqual(title.accessibilityLabel, "Initial")
        XCTAssertGreaterThan(view.intrinsicContentSize.height, 0)
        await committed(view) { view.updateData(#"{"title":"Updated"}"#) }
        XCTAssertEqual(title.accessibilityLabel, "Updated")
        let button = try XCTUnwrap(view.view(for: "action") as? UIControl)
        await committed(view) { button.sendActions(for: .touchUpInside) }
        XCTAssertEqual(title.accessibilityLabel, "Tapped")
    }

    @MainActor
    func testPrefetchedListUsesContentKeyAndAcceptsEdits() async throws {
        let list = try String(
            contentsOf: XCTUnwrap(Bundle.main.url(forResource: "typed-list", withExtension: "json")), encoding: .utf8)
        let ready = await prepare(list, key: nil)
        XCTAssertTrue(ready)
        let view = TXView(frame: CGRect(x: 0, y: 0, width: 320, height: 120), imageLoader: ViewImageLoader())
        defer { view.close() }
        view.loadTemplate(list)
        XCTAssertEqual(view.renderedSize.height, 120)
        let row = try XCTUnwrap(view.view(for: "feed/a/title/cell/root"))
        XCTAssertEqual(row.accessibilityLabel, "First title")
        await committed(view, when: { row.accessibilityLabel == "Edited" }) {
            view.applyListEdit(#"{"field":"rows","replace":{"key":"a","type":"title","title":"Edited"}}"#)
        }
    }

    @MainActor
    func testBatchPrefetchLimitAndConflictingContent() async {
        let requests = (0..<21).map { TXTemplatePrefetcher.Request(key: "batch-\($0)", json: source, width: 320) }
        let results = await withCheckedContinuation { continuation in
            TXTemplatePrefetcher.prefetch(requests) { continuation.resume(returning: $0) }
        }
        XCTAssertEqual(results, Array(repeating: true, count: 20) + [false])
        defer { TXTemplatePrefetcher.clear() }
        let view = TXView(frame: CGRect(x: 0, y: 0, width: 320, height: 120), imageLoader: ViewImageLoader())
        defer { view.close() }
        await committed(view) {
            view.loadTemplate(source.replacingOccurrences(of: "Initial", with: "New"), prefetchKey: "batch-0")
            XCTAssertNil(view.view(for: "title"))
        }
        XCTAssertEqual(view.view(for: "title")?.accessibilityLabel, "New")
    }

    @MainActor
    func testPrefetchInvalidationFallsBackToAsyncMount() async {
        for invalidate in [
            { TXTemplatePrefetcher.cancel(key: "card") },
            { TXTemplatePrefetcher.clear() },
            { NotificationCenter.default.post(name: UIApplication.didReceiveMemoryWarningNotification, object: nil) },
        ] {
            let ready = await prepare(source, key: "card")
            XCTAssertTrue(ready)
            invalidate()
            let view = TXView(frame: CGRect(x: 0, y: 0, width: 320, height: 120), imageLoader: ViewImageLoader())
            await committed(view) {
                view.loadTemplate(source, prefetchKey: "card")
                XCTAssertNil(view.view(for: "title"))
            }
            XCTAssertEqual(view.view(for: "title")?.accessibilityLabel, "Initial")
            view.close()
        }
    }

    @MainActor
    func testLoadsUpdatesEventsAndAutomaticWidth() async throws {
        let view = TXView(frame: CGRect(x: 0, y: 0, width: 320, height: 300), imageLoader: ViewImageLoader())
        defer { view.close() }
        view.onError = { XCTFail($0) }
        await committed(view) { view.loadTemplate(source) }
        let title = try XCTUnwrap(view.view(for: "title"))
        XCTAssertEqual(title.accessibilityLabel, "Initial")
        await committed(view) { view.updateData(#"{"title":"Updated"}"#) }
        XCTAssertTrue(view.view(for: "title") === title)
        XCTAssertEqual(title.accessibilityLabel, "Updated")
        let action = try XCTUnwrap(view.view(for: "action") as? UIControl)
        await committed(view) { action.sendActions(for: .touchUpInside) }
        XCTAssertEqual(title.accessibilityLabel, "Tapped")
        await committed(view) {
            view.frame.size.width = 240
            view.setNeedsLayout()
            view.layoutIfNeeded()
        }
        XCTAssertEqual(view.renderedSize.width, 240)
        XCTAssertEqual(view.intrinsicContentSize.height, view.renderedSize.height)
        XCTAssertEqual(view.intrinsicContentSize.width, UIView.noIntrinsicMetric)
    }

    @MainActor
    func testKeyedEditsQueueWithPatchesAndPreserveOrder() async {
        let view = TXView(imageLoader: ViewImageLoader())
        defer { view.close() }
        view.onError = { XCTFail($0) }
        view.loadTemplate(
            #"{"template":{"root":{"id":"title","type":"Text","props":{"text":"${data.rows[0].title}"}}},"data":{"rows":[{"key":"a","title":"Initial"}]}}"#
        )
        view.applyListEdit(#"{"field":"rows","before":"a","insert":{"key":"b","title":"First"}}"#)
        view.updateData(#"{"rows":[{"key":"c","title":"Reset"}]}"#)
        view.applyListEdit(#"{"field":"rows","replace":{"key":"c","title":"Queued"}}"#)
        await committed(view, when: { view.view(for: "title")?.accessibilityLabel == "Queued" }) {
            view.frame = CGRect(x: 0, y: 0, width: 300, height: 100)
            view.layoutIfNeeded()
        }
        await committed(view, when: { view.view(for: "title")?.accessibilityLabel == "Update 31" }) {
            for i in 0..<32 {
                view.applyListEdit("{\"field\":\"rows\",\"replace\":{\"key\":\"c\",\"title\":\"Update \(i)\"}}")
            }
        }
    }

    @MainActor
    func testDefersLoadAndDataUntilWidthIsAvailable() async {
        let view = TXView(imageLoader: ViewImageLoader())
        defer { view.close() }
        view.onError = { XCTFail($0) }
        view.loadTemplate(source)
        view.updateData(#"{"title":"Queued"}"#)
        XCTAssertNil(view.view(for: "title"))
        await committed(
            view, when: { view.view(for: "title")?.accessibilityLabel == "Queued" },
            {
                view.frame = CGRect(x: 0, y: 0, width: 300, height: 300)
                view.setNeedsLayout()
                view.layoutIfNeeded()
            })
        XCTAssertEqual(view.renderedSize.width, 300)
    }

    @MainActor
    func testDetachAndCustomComponentKeepTheirIdentity() async throws {
        let view = TXView(frame: CGRect(x: 0, y: 0, width: 300, height: 100), imageLoader: ViewImageLoader())
        defer { view.close() }
        view.onError = { XCTFail($0) }
        let factory = TXNativeComponentRegistry.Factory(
            create: { _ in UILabel() },
            update: { view, input in
                if case .string(let label)? = input.props["label"] { view.accessibilityLabel = label }
            })
        try view.registerComponent(#"{"name":"BusinessBadge","props":{"label":"string"}}"#, factory: factory)
        let first = UIView()
        let second = UIView()
        first.addSubview(view)
        await committed(view) {
            view.loadTemplate(
                #"{"template":{"root":{"id":"badge","type":"BusinessBadge","style":{"height":24},"props":{"label":"${data.label}"}}},"data":{"label":"Before"}}"#
            )
        }
        let badge = try XCTUnwrap(view.view(for: "badge"))
        view.removeFromSuperview()
        second.addSubview(view)
        XCTAssertFalse(view.isClosed)
        await committed(view) { view.updateData(#"{"label":"After"}"#) }
        XCTAssertTrue(view.view(for: "badge") === badge)
        XCTAssertEqual(badge.accessibilityLabel, "After")
        view.close()
        XCTAssertThrowsError(try view.registerComponent(#"{"name":"Other"}"#, factory: factory))
    }

    @MainActor
    func testCloseFromRenderCallbackIsTerminal() async {
        let view = TXView(frame: CGRect(x: 0, y: 0, width: 300, height: 100), imageLoader: ViewImageLoader())
        let done = expectation(description: "closed during render callback")
        view.onRendered = { _ in
            view.close()
            done.fulfill()
        }
        view.loadTemplate(source)
        await fulfillment(of: [done], timeout: 5)
        XCTAssertTrue(view.isClosed)
        XCTAssertEqual(view.renderedSize, .zero)
        XCTAssertNil(view.view(for: "title"))
        view.loadTemplate(source)
        view.updateData(#"{"title":"Ignored"}"#)
        view.close()
        XCTAssertTrue(view.isClosed)
    }

    @MainActor
    func testDeinitClosesResourcesAndRejectsLateImages() async throws {
        let loader = ViewImageLoader()
        weak var released: TXView?
        do {
            var view: TXView? = TXView(frame: CGRect(x: 0, y: 0, width: 300, height: 100), imageLoader: loader)
            released = view
            await committed(try XCTUnwrap(view)) {
                view?.loadTemplate(
                    #"{"template":{"root":{"id":"image","type":"Image","props":{"src":"https://example.com/image.png"},"style":{"height":40}}},"data":{}}"#
                )
            }
            XCTAssertEqual(loader.requests.count, 1)
            view = nil
        }
        XCTAssertNil(released)
        XCTAssertTrue(try XCTUnwrap(loader.requests.first).cancelled)
        loader.completions.first?(UIImage())
        XCTAssertNil(released)
    }
}

private final class RichSpanTap: UITapGestureRecognizer {
    let point: CGPoint
    init(at point: CGPoint) {
        self.point = point
        super.init(target: nil, action: nil)
    }
    override func location(in view: UIView?) -> CGPoint { point }
}

extension TXViewTests {
    @MainActor
    func testRichTextMountMeasurementAndSpanAction() async throws {
        let loader = ViewImageLoader()
        let view = TXView(frame: CGRect(x: 0, y: 0, width: 320, height: 200), imageLoader: loader)
        defer { view.close() }
        let input = #"""
            {"template":{"root":{"type":"RichText","id":"caption","style":{"width":96,"fontSize":16},
            "props":{"spans":[{"type":"text","text":"Open","action":"open"},{"type":"image","url":"fixture-icon","width":16,"height":18},
            {"type":"text","text":"${data.tail}"}]}}},"data":{"tail":" text that wraps across several lines"}}
            """#
        view.onError = { XCTFail($0) }
        await committed(view) { view.loadTemplate(input) }
        let host = try XCTUnwrap(view.view(for: "caption"))
        host.layoutIfNeeded()
        let rich = try XCTUnwrap(host.subviews.first { NSStringFromClass(type(of: $0)).hasSuffix(".RichTextView") })
        XCTAssertGreaterThan(host.bounds.height, 30)
        XCTAssertEqual(loader.requests.count, 1)
        let done = expectation(description: "Declared span action")
        view.onAction = { action in
            XCTAssertEqual(action.type, "open")
            XCTAssertEqual(action.targetID, "caption")
            XCTAssertEqual(action.eventType, "spanPress")
            done.fulfill()
        }
        let tap = NSSelectorFromString("handleContentTap:")
        XCTAssertTrue(rich.responds(to: tap))
        _ = rich.perform(tap, with: RichSpanTap(at: CGPoint(x: 6, y: 9)))
        await fulfillment(of: [done], timeout: 3)
        let height = host.bounds.height
        await committed(view) { view.updateData(#"{"tail":""}"#) }
        host.layoutIfNeeded()
        XCTAssertTrue(host === view.view(for: "caption"))
        XCTAssertLessThan(host.bounds.height, height)
    }

    @MainActor
    func testNestedTabsAndWaterfallList() async throws {
        let loader = ViewImageLoader()
        let view = TXView(imageLoader: loader)
        view.frame = CGRect(x: 0, y: 0, width: 390, height: 640)
        defer { view.close() }
        let input = #"""
            {"template":{"components":{"Header":{"props":{"label":"string"},"root":{"id":"h","type":"View","style":{"height":60,"backgroundColor":"#ffffff"},"children":[{"id":"ht","type":"Text","props":{"text":"${props.label}"}}]}},"Item":{"props":{"title":"string","h":"number"},"root":{"id":"c","type":"Column","style":{"backgroundColor":"#ffffff","padding":8},"children":[{"id":"b","type":"View","style":{"height":"${props.h}","backgroundColor":"#cccccc"}},{"id":"t","type":"Text","props":{"text":"${props.title}"}}]}}},"root":{"id":"root","type":"Scroll","props":{"orientation":"vertical"},"style":{"height":640},"children":[{"id":"wrap","type":"Column","children":[{"id":"banner","type":"View","style":{"height":48,"backgroundColor":"#eeeeee"}},{"id":"tabs","type":"Tabs","props":{"titles":"First,Second","selectedIndex":"${data.tab}","tabBarHeight":40},"style":{"height":640},"events":{"change":{"actions":[{"type":"setState","params":{"tab":"${event.payload.index}"}}]}},"children":[{"id":"list0","type":"List","props":{"orientation":"vertical","spanCount":2,"items":"${data.rows}"},"style":{"padding":8,"gap":8},"cells":{"header":{"component":"Header","props":{"label":"${item.label}"}},"item":{"component":"Item","props":{"title":"${item.title}","h":"${item.h}"}}}},{"id":"list1","type":"List","props":{"orientation":"vertical","spanCount":2,"items":"${data.altRows}"},"style":{"padding":8,"gap":8},"cells":{"item":{"component":"Item","props":{"title":"${item.title}","h":"${item.h}"}}}}]}]}]}},"data":{"tab":0,"rows":[{"key":"hdr","type":"header","fullSpan":true,"label":"Section"},{"key":"a","type":"item","title":"Alpha","h":120},{"key":"b","type":"item","title":"Beta","h":80},{"key":"c","type":"item","title":"Gamma","h":100}],"altRows":[{"key":"d","type":"item","title":"Delta","h":90}]}}
            """#
        view.onError = { XCTFail("nested tabs/waterfall error: \($0)") }
        await committed(view) { view.loadTemplate(input) }
        XCTAssertGreaterThan(view.renderedSize.height, 600)
        XCTAssertNotNil(view.view(for: "tabs"))
        XCTAssertNotNil(view.view(for: "list0"))
    }
}
