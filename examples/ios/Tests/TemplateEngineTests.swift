@_spi(Testing) import TemplateX
import UIKit
import XCTest

@testable import TemplateXDemo

@MainActor
private final class TestImageTask: TemplateImageLoadTask {
    var cancelled = false
    func cancel() { cancelled = true }
}

@MainActor
private final class TestImageLoader: TemplateImageLoader {
    var urls: [String] = []
    var tasks: [TestImageTask] = []
    var completions: [@MainActor (UIImage?) -> Void] = []

    func load(_ url: String, completion: @escaping @MainActor (UIImage?) -> Void) -> TemplateImageLoadTask? {
        urls.append(url)
        completions.append(completion)
        let task = TestImageTask()
        tasks.append(task)
        return task
    }
}

final class TemplateEngineTests: XCTestCase {
    @MainActor
    func testMusicHomeRendersBundledTemplateAndSelectsTrack() async throws {
        let templateURL = try XCTUnwrap(Bundle.main.url(forResource: "music-home", withExtension: "txb"))
        let dataURL = try XCTUnwrap(Bundle.main.url(forResource: "music-home.data", withExtension: "json"))
        let template = try Data(contentsOf: templateURL)
        let data = try String(contentsOf: dataURL, encoding: .utf8)
        let engine = TemplateEngine(debugSnapshots: true)
        defer { engine.close() }
        engine.onError = { XCTFail($0) }
        let tracks = "discover/fresh/trackSection/cell/items"
        let player = "discover/player/player/cell/"
        let loaded = expectation(description: "Track window rendered")
        var snapshot: TemplateRenderSnapshot?
        engine.onSnapshot = { value in
            guard snapshot == nil, value.nodes.contains(where: { $0.id == tracks + "/1/column/cell/third/root" }) else {
                return
            }
            snapshot = value
            loaded.fulfill()
        }
        engine.loadBinaryTemplate(template, data: data, width: 390)
        engine.setListWindow("discover", first: 0, count: 4)
        engine.setListWindow(tracks, first: 0, count: 1)
        await fulfillment(of: [loaded], timeout: 5)
        let initial = try XCTUnwrap(snapshot)
        XCTAssertEqual(initial.nodes.first { $0.id == "tabs" }?.type, "Tabs")
        XCTAssertEqual(
            initial.nodes.filter { ["discover", "playlists", "releases", "radio"].contains($0.id) }.map(\.type),
            Array(repeating: "List", count: 4))
        XCTAssertEqual(initial.nodes.first { $0.id == tracks }?.type, "List")
        let track = try XCTUnwrap(initial.nodes.first { $0.id == tracks + "/1/column/cell/third/root" })
        let cover = try XCTUnwrap(initial.nodes.first { $0.id == tracks + "/1/column/cell/third/cover" }?.url)
        let updated = expectation(description: "Track selected")
        snapshot = nil
        engine.onSnapshot = { value in
            guard snapshot == nil,
                value.nodes.first(where: { $0.id == player + "selectedTitle" })?.text == "Ferry Bell in Ochre"
            else { return }
            snapshot = value
            updated.fulfill()
        }
        engine.dispatch(track.action)
        await fulfillment(of: [updated], timeout: 5)
        let selected = try XCTUnwrap(snapshot)
        XCTAssertEqual(selected.nodes.first { $0.id == player + "selectedTitle" }?.text, "Ferry Bell in Ochre")
        XCTAssertEqual(selected.nodes.first { $0.id == player + "selectedSubtitle" }?.text, "Ochre Jetty")
        XCTAssertEqual(selected.nodes.first { $0.id == player + "selectedCover" }?.url, cover)
        XCTAssertEqual(selected.nodes.first { $0.id == tracks + "/1/column/cell/third/status" }?.text, "播放中")
        XCTAssertEqual(selected.nodes.first { $0.id == player + "toggle" }?.text, "Pause")
    }

    @MainActor
    func testGlobalHiThemeRetainsStateAndRemeasuresFonts() throws {
        let old = TemplateConfiguration.themeTokenProvider
        defer { try? TemplateConfiguration.configure(themeTokenProvider: old) }
        let provider = ExampleThemeTokenProvider.shared
        provider.isDark = false
        provider.scale = 1
        try TemplateConfiguration.configure(themeTokenProvider: provider)
        let url = try XCTUnwrap(Bundle.main.url(forResource: "theme", withExtension: "json"))
        let input = try String(contentsOf: url, encoding: .utf8)
        let first = TemplateSynchronousEngine()
        let second = TemplateSynchronousEngine()
        try first.load(input)
        try second.load(input)
        try first.updateData(#"{"clicks":3}"#)
        let light = try first.render(width: 320)
        provider.isDark = true
        try TemplateConfiguration.refreshTheme()
        let dark = try first.render(width: 320)
        let other = try second.render(width: 320)
        XCTAssertNotEqual(
            light.nodes.first { $0.id == "theme-title" }?.color, dark.nodes.first { $0.id == "theme-title" }?.color)
        XCTAssertEqual(
            dark.nodes.first { $0.id == "theme-title" }?.color, other.nodes.first { $0.id == "theme-title" }?.color)
        XCTAssertEqual(dark.nodes.first { $0.id == "theme-counter" }?.text, "已点击，状态保留")
        XCTAssertEqual(light.height, dark.height)
        provider.scale = 1.25
        try TemplateConfiguration.refreshTheme()
        let large = try first.render(width: 320)
        XCTAssertGreaterThan(large.height, dark.height)
        XCTAssertEqual(large.nodes.first { $0.id == "theme-title" }?.fontSize, 30)
        provider.isDark = false
        provider.scale = 1
    }

    @MainActor
    func testTypedListSelectsReusableCellComponents() throws {
        let url = try XCTUnwrap(Bundle.main.url(forResource: "typed-list", withExtension: "json"))
        let engine = TemplateSynchronousEngine()
        try engine.load(String(contentsOf: url, encoding: .utf8))
        let initial = try engine.render(width: 390)
        XCTAssertNil(initial.nodes.first { $0.id == "feed/a/title/cell/root" })
        try engine.setListWindow("feed", first: 0, count: 3)
        let visible = try engine.render(width: 390)
        XCTAssertEqual(visible.nodes.first { $0.id == "feed/a/title/cell/root" }?.text, "First title")
        XCTAssertEqual(visible.nodes.first { $0.id == "feed/b/note/cell/root" }?.text, "A reusable note")
        try engine.updateData(#"{"rows":[{"key":"a","type":"note","note":"Changed shape"}]}"#)
        let updated = try engine.render(width: 390)
        XCTAssertNil(updated.nodes.first { $0.id == "feed/a/title/cell/root" })
        XCTAssertEqual(updated.nodes.first { $0.id == "feed/a/note/cell/root" }?.text, "Changed shape")
    }

    @MainActor
    func testA2UIDocumentEngineUpdatesAndClickTimeContext() async throws {
        let updated = expectation(description: "A2UI data update")
        let engine = TemplateA2UIEngine(debugSnapshots: true)
        engine.onError = { XCTFail($0) }
        engine.onSnapshot = { snapshot in
            if snapshot.nodes.first(where: { $0.id == "title" })?.text == "iOS A2UI" {
                updated.fulfill()
            }
        }
        try engine.applyMessage(
            #"{"version":"v0.9.1","createSurface":{"surfaceId":"ios","catalogId":"https://a2ui.org/specification/v0_9_1/catalogs/basic/catalog.json"}}"#,
            width: 390)
        try engine.applyMessage(
            #"{"version":"v0.9.1","updateComponents":{"surfaceId":"ios","components":[{"id":"root","component":"Column","children":["title","button"]},{"id":"title","component":"Text","text":{"path":"/title"}},{"id":"button","component":"Button","child":"label","action":{"event":{"name":"tap","context":{"clicks":{"path":"/clicks"}}}}},{"id":"label","component":"Text","text":"Tap"}]}}"#,
            width: 390)
        try engine.applyMessage(
            #"{"version":"v0.9.1","updateDataModel":{"surfaceId":"ios","path":"/","value":{"title":"iOS A2UI","clicks":1}}}"#,
            width: 390)
        await fulfillment(of: [updated], timeout: 5)
        let action = try XCTUnwrap(
            JSONSerialization.jsonObject(with: Data(engine.action(for: "button").utf8)) as? [String: Any])
        let body = try XCTUnwrap(action["action"] as? [String: Any])
        XCTAssertEqual(body["surfaceId"] as? String, "ios")
        XCTAssertEqual((body["context"] as? [String: Int])?["clicks"], 1)
        XCTAssertNotNil(body["timestamp"] as? String)
        engine.close()
    }

    @MainActor
    func testReusableCompositionScopeAndNestedInputs() throws {
        let engine = TemplateSynchronousEngine()
        try engine.load(
            #"{"template":{"components":{"Label":{"props":{"value":"string"},"root":{"id":"root","type":"Text","props":{"text":"${props.value}"},"style":{"height":20}}}},"root":{"id":"page","type":"Column","children":[{"id":"left","type":"Component","component":"Label","props":{"value":"${data.left}"}},{"id":"right","type":"Component","component":"Label","props":{"value":"${data.right}"}}]}},"data":{"left":"One","right":"Two"}}"#
        )
        let first = try engine.render(width: 200)
        XCTAssertEqual(first.nodes.first { $0.id == "left/root" }?.text, "One")
        XCTAssertEqual(first.nodes.first { $0.id == "right/root" }?.text, "Two")
        try engine.updateData(#"{"left":"Changed"}"#)
        let updated = try engine.render(width: 200)
        XCTAssertEqual(updated.nodes.first { $0.id == "left/root" }?.text, "Changed")
        XCTAssertEqual(updated.nodes.first { $0.id == "right/root" }?.text, "Two")
    }

    @MainActor
    func testBusinessComponentRegistrationAndTypedProps() throws {
        let engine = TemplateSynchronousEngine()
        try engine.registerComponent(#"{"name":"BusinessBadge","props":{"label":"string","count":"number"}}"#)
        try engine.load(
            #"{"template":{"root":{"id":"badge","type":"BusinessBadge","props":{"label":"${data.label}","count":2},"style":{"height":24}}},"data":{"label":"Draft"}}"#
        )
        let first = try XCTUnwrap(engine.render(width: 200).nodes.first)
        XCTAssertEqual(first.type, "BusinessBadge")
        if case .string(let label)? = first.props?["label"] {
            XCTAssertEqual(label, "Draft")
        } else {
            XCTFail("missing typed custom prop")
        }
        try engine.updateData(#"{"label":"Published"}"#)
        let updated = try XCTUnwrap(engine.render(width: 200).nodes.first)
        if case .string(let label)? = updated.props?["label"] {
            XCTAssertEqual(label, "Published")
        } else {
            XCTFail("missing updated custom prop")
        }
        XCTAssertThrowsError(try engine.updateData(#"{"label":5}"#))
    }

    @MainActor
    func testCardSingleChildLayout() throws {
        let engine = TemplateSynchronousEngine()
        try engine.load(
            #"{"template":{"root":{"id":"surface","type":"Card","children":[{"id":"body","type":"View","style":{"height":20}}]}},"data":{}}"#
        )
        let snapshot = try engine.render(width: 200)
        XCTAssertEqual(snapshot.height, 52)
        XCTAssertEqual(snapshot.nodes.first?.type, "Card")
        XCTAssertEqual(snapshot.nodes.first?.padding, 16)
        XCTAssertEqual(snapshot.nodes.last?.x, 16)
        let view = NativeCardView(frame: .zero)
        XCTAssertEqual(view.layer.cornerRadius, 12)
        XCTAssertEqual(view.layer.borderWidth, 0, "Border painting belongs to the generic renderer")
        XCTAssertThrowsError(
            try engine.load(#"{"template":{"root":{"id":"surface","type":"Card","children":[]}},"data":{}}"#))
    }

    @MainActor
    func testImageAspectRatioAndPlatformLoaderCancellation() throws {
        let engine = TemplateSynchronousEngine()
        try engine.load(
            #"{"template":{"root":{"id":"image","type":"Image","props":{"url":"${data.url}","description":"Cover","fit":"contain"},"style":{"aspectRatio":2}}},"data":{"url":"https://example.com/old.png"}}"#
        )
        let loader = TestImageLoader()
        let view = NativeImageView(loader: loader)
        let initial = try XCTUnwrap(engine.render(width: 200).nodes.first)
        XCTAssertEqual(initial.height, 100)
        view.configure(initial)
        XCTAssertEqual(loader.urls, ["https://example.com/old.png"])
        XCTAssertEqual(view.accessibilityLabel, "Cover")
        try engine.updateData(#"{"url":"https://example.com/new.png"}"#)
        view.configure(try XCTUnwrap(engine.render(width: 200).nodes.first))
        XCTAssertTrue(loader.tasks[0].cancelled)
        loader.completions[0](UIImage())
        XCTAssertNil(view.image)
        let next = UIImage()
        loader.completions[1](next)
        XCTAssertTrue(view.image === next)
    }

    @MainActor
    func testNativeBatchOwnsNestedValuesAfterClose() async {
        let engine = TemplateEngine()
        let received = expectation(description: "typed payload")
        var retained: TemplateJSONValue?
        engine.onError = { XCTFail($0) }
        engine.onBatch = { operations in
            for case .property(_, .props, "payload", let value) in operations {
                retained = value
                engine.close()
                received.fulfill()
                return
            }
        }
        engine.registerComponent(#"{"name":"TestPayload","props":{"payload":"object"}}"#)
        engine.load(
            #"{"template":{"root":{"id":"x","type":"TestPayload","style":{"height":40},"props":{"payload":{"entries":[true,3.5,null,"a\u0000b"]}}}},"data":{}}"#,
            width: 320)
        await fulfillment(of: [received], timeout: 5)
        guard case .object(let fields) = retained, case .array(let entries) = fields["entries"], entries.count == 4,
            case .boolean(true) = entries[0], case .number(3.5) = entries[1], case .null = entries[2],
            case .string("a\0b") = entries[3]
        else { return XCTFail("native batch lost nested property values") }
    }

    @MainActor
    func testAsyncShellEventOrderAndCallbackClose() async throws {
        let loaded = expectation(description: "initial snapshot")
        let updated = expectation(description: "updated snapshot")
        let engine = TemplateEngine(debugSnapshots: true)
        var handle = ""
        engine.onError = { XCTFail($0) }
        engine.onSnapshot = { snapshot in
            if snapshot.revision == 1 {
                handle = snapshot.nodes.first { $0.id == "button" }?.action ?? ""
                loaded.fulfill()
            } else if snapshot.revision == 3 {
                XCTAssertEqual(snapshot.nodes.first { $0.id == "label" }?.text, "latest✓")
                engine.close()
                updated.fulfill()
            }
        }
        engine.load(
            #"""
            {"template":{"root":{"id":"root","type":"Column","children":[
              {"id":"label","type":"Text","props":{"text":"${data.title}"}},
              {"id":"button","type":"Button","props":{"text":"修改"},
               "events":{"press":{"action":"set","params":{"title":"${concat(data.title,event.payload.suffix)}"}}}}
            ]}},"data":{"title":"initial"}}
            """#, width: 390)
        await fulfillment(of: [loaded], timeout: 5)
        XCTAssertFalse(handle.isEmpty)
        engine.updateData(#"{"title":"latest"}"#)
        engine.dispatch(handle, payload: #"{"suffix":"✓"}"#)
        await fulfillment(of: [updated], timeout: 5)
    }

    @MainActor
    func testAsyncCloseBeforeQueuedInitialization() async {
        let unexpected = expectation(description: "callback after close")
        unexpected.isInverted = true
        for _ in 0..<30 {
            let engine = TemplateEngine(debugSnapshots: true)
            engine.onSnapshot = { _ in unexpected.fulfill() }
            engine.load(
                #"{"template":{"root":{"id":"text","type":"Text","props":{"text":"hello"}}},"data":{}}"#, width: 390)
            engine.close()
        }
        await fulfillment(of: [unexpected], timeout: 0.5)
    }

    @MainActor
    func testAsyncOperationErrorSurvivesSnapshotCoalescing() async {
        let loaded = expectation(description: "initial snapshot")
        let failed = expectation(description: "operation error")
        let engine = TemplateEngine(debugSnapshots: true)
        var didLoad = false
        engine.onSnapshot = { snapshot in
            if snapshot.revision == 1 && !didLoad {
                didLoad = true
                loaded.fulfill()
            }
        }
        engine.onError = { message in
            XCTAssertTrue(message.contains("event handle"))
            failed.fulfill()
        }
        engine.load(
            #"{"template":{"root":{"id":"text","type":"Text","props":{"text":"hello"}}},"data":{}}"#, width: 390)
        await fulfillment(of: [loaded], timeout: 5)
        engine.dispatch("invalid")
        engine.resize(320)
        await fulfillment(of: [failed], timeout: 5)
        engine.close()
    }

    @MainActor
    func testNativeTextMeasurementRespondsToWidthAndMaxLines() throws {
        let engine = TemplateSynchronousEngine()
        try engine.load(
            #"""
            {"template":{"root":{"id":"text","type":"Text","props":{"text":"这是一段用于验证原生文字排版的长文本，宽度变窄后应当增加行数，不能再使用固定的文本高度。"},"style":{"fontSize":20,"maxLines":"${data.lines}"}}},"data":{"lines":0}}
            """#)
        let wide = try engine.render(width: 390)
        let narrow = try engine.render(width: 160)
        XCTAssertGreaterThan(narrow.height, wide.height)
        try engine.updateData(#"{"lines":1}"#)
        let single = try engine.render(width: 160)
        XCTAssertGreaterThan(single.height, 0)
        XCTAssertLessThan(single.height, narrow.height)
    }

    @MainActor
    func testSharedAspectRatioAndAutoDimensions() throws {
        let engine = TemplateSynchronousEngine()
        try engine.load(
            #"""
            {"template":{"root":{"id":"root","type":"View","style":{"width":200,"height":300},"children":[
              {"id":"view","type":"View","style":{"width":"${data.width}","height":"auto","aspectRatio":"${data.ratio}"}},
              {"id":"text","type":"Text","props":{"text":"Ratio"},"style":{"width":60,"height":"auto","aspectRatio":2}},
              {"id":"image","type":"Image","props":{"url":"asset://cover"},"style":{"width":100,"height":"auto","aspectRatio":2}}
            ]}},"data":{"width":80,"ratio":2}}
            """#)
        let initial = try engine.render(width: 200)
        XCTAssertEqual(initial.nodes.first { $0.id == "root" }?.width, 200)
        XCTAssertEqual(initial.nodes.first { $0.id == "view" }?.height, 40)
        XCTAssertEqual(initial.nodes.first { $0.id == "text" }?.height, 30)
        XCTAssertEqual(initial.nodes.first { $0.id == "image" }?.height, 50)
        try engine.updateData(#"{"width":"auto","ratio":4}"#)
        let updated = try engine.render(width: 200)
        XCTAssertEqual(updated.nodes.first { $0.id == "view" }?.width, 200)
        XCTAssertEqual(updated.nodes.first { $0.id == "view" }?.height, 50)
        XCTAssertThrowsError(try engine.updateData(#"{"ratio":0}"#))
        XCTAssertEqual(try engine.render(width: 200).nodes.first { $0.id == "view" }?.height, 50)
        XCTAssertEqual(try engine.render(width: 390).nodes.first { $0.id == "root" }?.width, 200)
    }

    @MainActor
    func testSwiftCxxLateEventAndRollback() throws {
        let engine = TemplateSynchronousEngine()
        try engine.load(
            #"""
            {"template":{"root":{"id":"root","type":"Column","children":[
              {"id":"label","type":"Text","props":{"text":"${data.title}"}},
              {"id":"button","type":"Button","props":{"text":"修改","disabled":"${data.locked}"},
               "events":{"press":{"action":"set","params":{"title":"${concat(data.title, event.payload.suffix)}"}}}}
            ]}},"data":{"title":"原始","locked":false}}
            """#)
        let initial = try engine.render(width: 390)
        let handle = try XCTUnwrap(initial.nodes.first { $0.id == "button" }?.action)
        XCTAssertFalse(handle.isEmpty)
        try engine.updateData(#"{"title":"最新"}"#)
        try engine.dispatch(handle, payload: #"{"suffix":"✓"}"#)
        let updated = try engine.render(width: 390)
        XCTAssertEqual(updated.nodes.first { $0.id == "label" }?.text, "最新✓")
        XCTAssertEqual(updated.revision, initial.revision + 2)
        XCTAssertThrowsError(try engine.dispatch(handle))
        XCTAssertEqual(try engine.render(width: 390).revision, updated.revision)
        XCTAssertThrowsError(try engine.updateData(#"{"title":42}"#))
        XCTAssertEqual(try engine.render(width: 390).nodes.first { $0.id == "label" }?.text, "最新✓")
        try engine.updateData(#"{"locked":true}"#)
        XCTAssertThrowsError(try engine.dispatch(handle, payload: #"{"suffix":"!"}"#))
        XCTAssertThrowsError(try engine.render(width: .nan))
    }

    @MainActor
    func testSharedDemoRefreshResetAndInstances() throws {
        let url = try XCTUnwrap(Bundle.main.url(forResource: "card", withExtension: "json"))
        let json = try String(contentsOf: url, encoding: .utf8)
        for _ in 0..<10 {
            let engine = TemplateSynchronousEngine()
            try engine.load(json)
            let initial = try engine.render(width: 390)
            XCTAssertEqual(initial.nodes.count, 22)
            XCTAssertEqual(initial.nodes.first { $0.id == "compositionClicks/value" }?.text, "未触发")
            XCTAssertEqual(initial.nodes.first { $0.id == "compositionItems/value" }?.text, "3 项")
            let edit = try XCTUnwrap(initial.nodes.first { $0.id == "edit" }?.action)
            try engine.dispatch(edit)
            XCTAssertEqual(try engine.render(width: 390).nodes.first { $0.id == "headline" }?.text, "文本已更新，四端同一份逻辑")
            XCTAssertEqual(
                try engine.render(width: 390).nodes.first { $0.id == "compositionClicks/value" }?.text, "已触发")
            let refresh = try XCTUnwrap(initial.nodes.first { $0.id == "refresh" }?.action)
            try engine.dispatch(refresh)
            let refreshed = try engine.render(width: 390)
            XCTAssertEqual(refreshed.nodes.count, 19)
            XCTAssertEqual(refreshed.nodes.first { $0.id == "compositionItems/value" }?.text, "2 项")
            XCTAssertLessThan(refreshed.height, initial.height)
            try engine.load(json)
            XCTAssertThrowsError(try engine.dispatch(edit))
            let other = TemplateSynchronousEngine()
            try other.load(json)
            let newHandle = try XCTUnwrap(try engine.render(width: 390).nodes.first { $0.id == "edit" }?.action)
            XCTAssertThrowsError(try other.dispatch(newHandle))
            XCTAssertEqual(try other.render(width: 320).nodes.count, 22)
        }
    }
}

extension TemplateEngineTests {
    @MainActor
    func testTypedTextCacheIsolatesTypographyAndExactUTF8() throws {
        let base = "Cache specimen e\u{301}\nsecond line wraps across the available width"
        let baseline: [String: Any] = [
            "fontSize": 19, "fontWeight": 400, "lineHeight": 24, "letterSpacing": 0, "textAlign": "left", "maxLines": 0,
        ]
        func measure(_ text: String, _ style: [String: Any]) throws -> (CGFloat, Int) {
            let node: [String: Any] = ["id": "probe", "type": "Text", "props": ["text": text], "style": style]
            let data = try JSONSerialization.data(withJSONObject: ["template": ["root": node], "data": [:]])
            let engine = TemplateSynchronousEngine()
            try engine.load(String(decoding: data, as: UTF8.self))
            let before = TemplateSynchronousEngine.textMeasurementCacheHits
            let height = try engine.render(width: 193).height
            return (height, TemplateSynchronousEngine.textMeasurementCacheHits - before)
        }
        // Each new engine performs Yoga measurement with an undefined height.
        // Repeating a key hits even when its first layout needed multiple measurements.
        func verify(_ text: String, _ style: [String: Any]) throws -> CGFloat {
            let first = try measure(text, style)
            let second = try measure(text, style)
            XCTAssertEqual(first.0, second.0)
            XCTAssertGreaterThan(second.1, first.1)
            return first.0
        }
        let height = try verify(base, baseline)
        XCTAssertLessThan(try verify(base, baseline.merging(["maxLines": 1]) { $1 }), height)
        for change: [String: Any] in [
            ["fontWeight": 700], ["letterSpacing": 2], ["lineHeight": 34], ["textAlign": "right"],
            ["textAlign": "center"],
        ] {
            _ = try verify(base, baseline.merging(change) { $1 })
        }
        _ = try verify(base.precomposedStringWithCanonicalMapping, baseline)
    }

    @MainActor
    func testGlobalTextMeasureCacheSharesSizesAcrossEnginesAndSeparatesInputs() throws {
        let text = String(repeating: "Measured text with spaces ", count: 16)
        func measure(_ width: CGFloat, _ font: Int) throws -> CGFloat {
            let engine = TemplateSynchronousEngine()
            try engine.load(
                #"{"template":{"root":{"id":"t","type":"Text","props":{"text":"\#(text)"},"style":{"fontSize":\#(font)}}},"data":{}}"#
            )
            return try engine.render(width: width).height
        }
        let narrow = try measure(180, 16)
        let hits = TemplateSynchronousEngine.textMeasurementCacheHits
        XCTAssertEqual(try measure(180, 16), narrow)
        XCTAssertGreaterThan(TemplateSynchronousEngine.textMeasurementCacheHits, hits)
        XCTAssertLessThan(try measure(350, 16), narrow)
        XCTAssertGreaterThan(try measure(180, 28), narrow)
    }
}
