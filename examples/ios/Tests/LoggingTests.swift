@_spi(Testing) import TemplateX
import XCTest

private final class LogLifetime: Sendable {
    let onRelease: @Sendable () -> Void
    init(onRelease: @escaping @Sendable () -> Void = {}) { self.onRelease = onRelease }
    func retainThroughCallback() {}
    deinit { onRelease() }
}

final class LoggingTests: XCTestCase {
    override func tearDown() {
        TXLogging.setLogCallback(nil)
        super.tearDown()
    }

    @MainActor
    func testWorkerErrorReachesHostAndRenderingContinues() async throws {
        let logged = expectation(description: "worker log")
        let failed = expectation(description: "operation error")
        let rendered = expectation(description: "render after error")
        XCTAssertTrue(
            TXLogging.setLogCallback { level, message in
                XCTAssertFalse(Thread.isMainThread)
                XCTAssertEqual(level, .error)
                XCTAssertTrue(message.contains("invalid JSON"))
                logged.fulfill()
            })
        let engine = TXTemplateEngine()
        defer { engine.close() }
        engine.onError = { _ in failed.fulfill() }
        engine.registerComponent("{")
        await fulfillment(of: [logged, failed], timeout: 5)
        TXLogging.setLogCallback(nil)
        engine.onError = { XCTFail($0) }
        engine.onBatch = { _ in rendered.fulfill() }
        engine.load(#"{"template":{"root":{"id":"root","type":"View"}},"data":{}}"#, width: 320)
        await fulfillment(of: [rendered], timeout: 5)
    }

    func testReplacementAndDisableReleaseCapturedObjects() {
        var first: LogLifetime? = LogLifetime()
        weak let retainedFirst = first
        XCTAssertTrue(TXLogging.setLogCallback { [owner = first!] _, _ in owner.retainThroughCallback() })
        first = nil
        XCTAssertNotNil(retainedFirst)
        var second: LogLifetime? = LogLifetime()
        weak let retainedSecond = second
        XCTAssertTrue(TXLogging.setLogCallback { [owner = second!] _, _ in owner.retainThroughCallback() })
        second = nil
        XCTAssertNil(retainedFirst)
        XCTAssertNotNil(retainedSecond)
        XCTAssertTrue(TXLogging.setLogCallback(nil))
        XCTAssertNil(retainedSecond)
    }

    @MainActor
    func testReentrantDisableRetainsContextUntilCallbackReturns() {
        let finished = expectation(description: "callback finished")
        let released = expectation(description: "captured object released")
        var owner: LogLifetime? = LogLifetime { released.fulfill() }
        weak let retained = owner
        XCTAssertTrue(
            TXLogging.setLogCallback { [owner = owner!] _, _ in
                XCTAssertTrue(TXLogging.setLogCallback(nil))
                owner.retainThroughCallback()
                finished.fulfill()
            })
        owner = nil
        let runtime = TXSynchronousTemplateEngine()
        XCTAssertThrowsError(try runtime.registerComponent("{"))
        wait(for: [finished, released], timeout: 5, enforceOrder: true)
        XCTAssertNil(retained)
        // A subsequent error must not call the now-unregistered callback.
        XCTAssertThrowsError(try runtime.registerComponent("{"))
    }
}
