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
