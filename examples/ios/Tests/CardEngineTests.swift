import XCTest
@testable import TemplateXDemo
import TemplateXApple

final class CardEngineTests: XCTestCase {
    @MainActor
    func testAsyncShellEventOrderAndCallbackClose() async throws {
        let loaded = expectation(description: "initial snapshot")
        let updated = expectation(description: "updated snapshot")
        let engine = AsyncCardEngine()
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
        engine.load(#"""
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
            let engine = AsyncCardEngine()
            engine.onSnapshot = { _ in unexpected.fulfill() }
            engine.load(#"{"template":{"root":{"id":"text","type":"Text","props":{"text":"hello"}}},"data":{}}"#, width: 390)
            engine.close()
        }
        await fulfillment(of: [unexpected], timeout: 0.5)
    }

    @MainActor
    func testAsyncOperationErrorSurvivesSnapshotCoalescing() async {
        let loaded = expectation(description: "initial snapshot")
        let failed = expectation(description: "operation error")
        let engine = AsyncCardEngine()
        var didLoad = false
        engine.onSnapshot = { snapshot in
            if snapshot.revision == 1 && !didLoad { didLoad = true; loaded.fulfill() }
        }
        engine.onError = { message in
            XCTAssertTrue(message.contains("event handle"))
            failed.fulfill()
        }
        engine.load(#"{"template":{"root":{"id":"text","type":"Text","props":{"text":"hello"}}},"data":{}}"#, width: 390)
        await fulfillment(of: [loaded], timeout: 5)
        engine.dispatch("invalid")
        engine.resize(320)
        await fulfillment(of: [failed], timeout: 5)
        engine.close()
    }

    @MainActor
    func testNativeTextMeasurementRespondsToWidthAndMaxLines() throws {
        let engine = CardEngine()
        try engine.load(#"""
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
    func testSwiftCxxLateEventAndRollback() throws {
        let engine = CardEngine()
        try engine.load(#"""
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
            let engine = CardEngine()
            try engine.load(json)
            let initial = try engine.render(width: 390)
            XCTAssertEqual(initial.nodes.count, 16)
            let edit = try XCTUnwrap(initial.nodes.first { $0.id == "edit" }?.action)
            try engine.dispatch(edit)
            XCTAssertEqual(try engine.render(width: 390).nodes.first { $0.id == "headline" }?.text, "文本已更新，四端同一份逻辑")
            let refresh = try XCTUnwrap(initial.nodes.first { $0.id == "refresh" }?.action)
            try engine.dispatch(refresh)
            let refreshed = try engine.render(width: 390)
            XCTAssertEqual(refreshed.nodes.count, 13)
            XCTAssertLessThan(refreshed.height, initial.height)
            try engine.load(json)
            XCTAssertThrowsError(try engine.dispatch(edit))
            let other = CardEngine()
            try other.load(json)
            let newHandle = try XCTUnwrap(try engine.render(width: 390).nodes.first { $0.id == "edit" }?.action)
            XCTAssertThrowsError(try other.dispatch(newHandle))
            XCTAssertEqual(try other.render(width: 320).nodes.count, 16)
        }
    }
}
