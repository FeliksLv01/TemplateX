import XCTest
import UIKit
import TemplateXApple

@MainActor
private final class RendererImageLoader: ImageLoader {
    final class Request: ImageLoadTask {
        var cancelled = false
        func cancel() { cancelled = true }
    }
    var requests: [Request] = []
    var completions: [@MainActor (UIImage?) -> Void] = []
    func load(_ url: String, completion: @escaping @MainActor (UIImage?) -> Void) -> ImageLoadTask? {
        let request = Request(); requests.append(request); completions.append(completion); return request
    }
}

final class NativeRendererTests: XCTestCase {
    private let a2uiCreate = #"{"version":"v0.9.1","createSurface":{"surfaceId":"ios","catalogId":"https://a2ui.org/specification/v0_9_1/catalogs/basic/catalog.json"}}"#
    private let a2uiComponents = #"{"version":"v0.9.1","updateComponents":{"surfaceId":"ios","components":[{"id":"root","component":"Column","children":["title","button"]},{"id":"title","component":"Text","text":{"path":"/title"}},{"id":"button","component":"Button","child":"label","action":{"event":{"name":"tap","context":{"clicks":{"path":"/clicks"}}}}},{"id":"label","component":"Text","text":"Tap"}]}}"#
    private let a2uiData = #"{"version":"v0.9.1","updateDataModel":{"surfaceId":"ios","path":"/","value":{"title":"initial","clicks":1}}}"#
    private let a2uiDelete = #"{"version":"v0.9.1","deleteSurface":{"surfaceId":"ios"}}"#

    @MainActor
    private func mountA2UI(_ engine: A2UIDocumentEngine) throws {
        try engine.applyMessage(a2uiCreate, width: 300)
        try engine.applyMessage(a2uiData, width: 300)
        try engine.applyMessage(a2uiComponents, width: 300)
    }

    @MainActor
    func testA2UITypedUIKitReuseActionsAndRecreation() async throws {
        let engine = A2UIDocumentEngine(), host = UIView(), loader = RendererImageLoader()
        var renderer = NativeRenderer(host: host, engine: engine, imageLoader: loader)
        defer { engine.close(); renderer.close() }
        engine.onSnapshot = { _ in XCTFail("A2UI emitted compatibility snapshot") }
        engine.onError = { XCTFail($0) }
        engine.onDeleted = { renderer.close() }
        var done = expectation(description: "initial mount")
        var received: [RenderOperation] = []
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
        try engine.applyMessage(#"{"version":"v0.9.1","updateDataModel":{"surfaceId":"ios","path":"/","value":{"title":"updated","clicks":2}}}"#, width: 300)
        await fulfillment(of: [done], timeout: 5)
        XCTAssertTrue(renderer.view(for: "title") === title)
        XCTAssertTrue(renderer.view(for: "button") === button)
        XCTAssertEqual(title.accessibilityLabel, "updated")
        XCTAssertFalse(received.contains { if case .create = $0 { return true }; return false })
        var actions: [String] = []
        engine.onAction = { actions.append($0) }
        button.sendActions(for: .touchUpInside)
        let event = try XCTUnwrap(JSONSerialization.jsonObject(with: Data(try XCTUnwrap(actions.first).utf8)) as? [String: Any])
        let body = try XCTUnwrap(event["action"] as? [String: Any])
        XCTAssertEqual((body["context"] as? [String: Int])?["clicks"], 2)
        XCTAssertEqual(body["sourceComponentId"] as? String, "button")
        XCTAssertNotNil(body["timestamp"])
        done = expectation(description: "reorder")
        try engine.applyMessage(#"{"version":"v0.9.1","updateComponents":{"surfaceId":"ios","components":[{"id":"root","component":"Column","children":["button","title"]}]}}"#, width: 300)
        await fulfillment(of: [done], timeout: 5)
        XCTAssertTrue(renderer.view(for: "root")?.subviews.first === button)
        XCTAssertTrue(renderer.view(for: "title") === title)
        try engine.applyMessage(a2uiDelete, width: 300)
        XCTAssertTrue(host.subviews.isEmpty)
        XCTAssertThrowsError(try engine.action(for: "button"))
        renderer = NativeRenderer(host: host, engine: engine, imageLoader: loader)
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
        let engine = A2UIDocumentEngine(), host = UIView(), loader = RendererImageLoader()
        var renderer = NativeRenderer(host: host, engine: engine, imageLoader: loader)
        defer { engine.close(); renderer.close() }
        engine.onError = { XCTFail($0) }
        var deleted = 0
        engine.onDeleted = { renderer.close(); deleted += 1 }
        let unexpected = expectation(description: "removed surface callback"); unexpected.isInverted = true
        engine.onBatch = { _ in unexpected.fulfill() }
        try mountA2UI(engine)
        try engine.applyMessage(a2uiDelete, width: 300)
        await fulfillment(of: [unexpected], timeout: 0.2)
        XCTAssertEqual(deleted, 1)
        renderer = NativeRenderer(host: host, engine: engine, imageLoader: loader)
        let resetUnexpected = expectation(description: "reset surface callback"); resetUnexpected.isInverted = true
        engine.onBatch = { _ in resetUnexpected.fulfill() }
        try mountA2UI(engine)
        engine.reset()
        await fulfillment(of: [resetUnexpected], timeout: 0.2)
        XCTAssertEqual(deleted, 2)
        XCTAssertTrue(host.subviews.isEmpty)
        renderer = NativeRenderer(host: host, engine: engine, imageLoader: loader)
        let ready = expectation(description: "mount after reset")
        engine.onBatch = { operations in try renderer.apply(operations); ready.fulfill() }
        try mountA2UI(engine)
        await fulfillment(of: [ready], timeout: 5)
        XCTAssertEqual(renderer.view(for: "title")?.accessibilityLabel, "initial")
        let closeUnexpected = expectation(description: "closed surface callback"); closeUnexpected.isInverted = true
        engine.onBatch = { _ in closeUnexpected.fulfill() }
        engine.resize(200)
        engine.close(); renderer.close()
        XCTAssertThrowsError(try engine.applyMessage(a2uiCreate, width: 300))
        XCTAssertThrowsError(try engine.action(for: "button"))
        await fulfillment(of: [closeUnexpected], timeout: 0.2)
    }

    @MainActor
    func testA2UIConsumerFailureClosesEntryPoint() async throws {
        let engine = A2UIDocumentEngine()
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
        let engine = AsyncDocumentEngine(), host = UIView(), loader = RendererImageLoader()
        let renderer = NativeRenderer(host: host, engine: engine, imageLoader: loader)
        defer { engine.close(); renderer.close() }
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
        XCTAssertNil(renderer.view(for: "list/a/label")); XCTAssertNil(first.superview)
        await commit { engine.updateData(#"{"items":[{"id":"a","text":"new"},{"id":"b","text":"B"}]}"#) }
        XCTAssertFalse(renderer.view(for: "list/a/label") === first)
        XCTAssertTrue(renderer.view(for: "list/b/label") === second)
        await commit { engine.load(#"{"template":{"root":{"id":"root","type":"Text","props":{"text":"replacement"}}},"data":{}}"#, width: 300) }
        XCTAssertEqual(host.subviews.count, 1)
        XCTAssertTrue(host.subviews.first === renderer.view(for: "root"))
        XCTAssertNil(renderer.view(for: "list")); XCTAssertNil(second.superview)
        await commit { engine.load(input, width: 300) }
        XCTAssertFalse(renderer.view(for: "button") === oldButton)
        let stale = expectation(description: "old View must not dispatch new handle"); stale.isInverted = true
        engine.onBatch = { _ in stale.fulfill() }
        oldButton.sendActions(for: .touchUpInside)
        await fulfillment(of: [stale], timeout: 0.2)
        renderer.close(); XCTAssertTrue(host.subviews.isEmpty)
    }

    @MainActor
    func testNullClearCustomAndImageLifetime() throws {
        let engine = AsyncDocumentEngine(), host = UIView(), loader = RendererImageLoader()
        let registry = NativeComponentRegistry()
        var initialLabel: String?
        try registry.register(#"{"name":"Badge","props":{"label":"string"}}"#, with: engine,
            factory: .init(create: { node in
                if case let .string(value)? = node.props?["label"] { initialLabel = value }
                return UIView()
            }, update: { _, _ in }))
        let renderer = NativeRenderer(host: host, engine: engine, imageLoader: loader, components: registry)
        defer { engine.close(); renderer.close() }
        try renderer.apply([
            .create("root", "View"), .create("image", "Image"), .property("image", .props, "url", .string("https://example.test/image")),
            .create("badge", "Badge"), .property("badge", .props, "label", .string("ready")),
            .insert("root", "image", 0), .insert("root", "badge", 1), .root("root"),
            .layout("image", CGRect(x: 5, y: 5, width: 20, height: 20))
        ])
        XCTAssertEqual(initialLabel, "ready"); XCTAssertEqual(loader.requests.count, 1)
        let image = try XCTUnwrap(renderer.view(for: "image") as? NativeImageView)
        try renderer.apply([.remove("root", "image"), .insert("root", "image", 1)])
        image.didMoveToWindow() // Detached renderer-owned images retain their request.
        XCTAssertFalse(loader.requests[0].cancelled)
        XCTAssertTrue(renderer.view(for: "image") === image)
        let decoded = try JSONDecoder().decode([RenderOperation].self, from: Data(#"[{"op":"property","id":"badge","domain":"props","name":"label","remove":false,"value":null}]"#.utf8))
        try renderer.apply(decoded)
        if case .null? = renderer.resolvedNode("badge")?.props?["label"] {} else { XCTFail("Null became removal") }
        try renderer.apply([.property("badge", .props, "label", nil), .remove("root", "image"), .delete("image")])
        XCTAssertNil(renderer.resolvedNode("badge")?.props?["label"])
        XCTAssertTrue(loader.requests[0].cancelled)
        loader.completions[0](UIImage()); XCTAssertNil(image.image)
    }

    @MainActor
    func testConsumerFailureClosesStream() async {
        let engine = AsyncDocumentEngine()
        let failed = expectation(description: "consumer error")
        let unexpected = expectation(description: "callback after failure"); unexpected.isInverted = true
        engine.onBatch = { _ in throw NSError(domain: "test", code: 1) }
        engine.onError = { _ in failed.fulfill() }
        engine.load(#"{"template":{"root":{"id":"root","type":"View"}},"data":{}}"#, width: 300)
        await fulfillment(of: [failed], timeout: 5)
        engine.onBatch = { _ in unexpected.fulfill() }
        engine.resize(200)
        await fulfillment(of: [unexpected], timeout: 0.2)
        engine.close()
    }
}
