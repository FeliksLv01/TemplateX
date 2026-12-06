import TemplateX
import UIKit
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

final class TXViewTests: XCTestCase {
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
