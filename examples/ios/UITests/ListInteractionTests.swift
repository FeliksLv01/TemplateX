import XCTest

final class ListInteractionTests: XCTestCase {
    @MainActor
    func testMusicHomeNestedSwipes() {
        let app = XCUIApplication()
        app.launchArguments = ["--music-home-demo"]
        app.launch()
        let albums = "discover/recommended/playlistSection/cell/items"
        let list = app.collectionViews[albums]
        XCTAssertTrue(list.waitForExistence(timeout: 5))
        let first = app.descendants(matching: .any)[albums + "/1/playlist/cell/title"].firstMatch
        XCTAssertTrue(first.isHittable)
        let initialX = first.frame.minX
        list.swipeLeft()
        XCTAssertTrue(list.isHittable)
        XCTAssertTrue(!first.isHittable || first.frame.minX < initialX)
        let hero = app.buttons["discover/hero/hero/cell/heroPlay"]
        let banner = app.descendants(matching: .any)["discover/hero/hero/cell/heroTitle"].firstMatch
        XCTAssertTrue(hero.isHittable)
        banner.swipeLeft()
        let next = app.buttons["playlists/player/player/cell/toggle"]
        XCTAssertTrue(next.waitForExistence(timeout: 5))
        XCTAssertTrue(next.isHittable)
        XCTAssertFalse(hero.isHittable)
        for (outgoing, incoming) in [("playlists", "releases"), ("releases", "radio")] {
            let page = app.collectionViews[outgoing]
            let player = app.buttons["\(outgoing)/player/player/cell/toggle"]
            let y = (player.frame.midY - page.frame.minY) / page.frame.height
            let start = page.coordinate(withNormalizedOffset: CGVector(dx: 0.9, dy: y))
            let end = page.coordinate(withNormalizedOffset: CGVector(dx: 0.1, dy: y))
            start.press(forDuration: 0.05, thenDragTo: end)
            let nextPlayer = app.buttons["\(incoming)/player/player/cell/toggle"]
            XCTAssertTrue(nextPlayer.waitForExistence(timeout: 5))
            XCTAssertTrue(nextPlayer.isHittable)
        }
    }

    @MainActor
    func testExampleThemeChangesPreserveCounterAndRelayout() {
        let app = XCUIApplication()
        app.launchArguments = ["--theme-demo"]
        app.launch()
        let title = app.descendants(matching: .any)["theme-title"].firstMatch
        XCTAssertTrue(title.waitForExistence(timeout: 5))
        capture("ios-theme-light")
        let initialHeight = title.frame.height
        let action = app.buttons["theme-action"]
        if !action.isHittable { app.swipeUp() }
        XCTAssertTrue(action.waitForExistence(timeout: 5))
        action.tap()
        let counter = app.descendants(matching: .any)["theme-counter"].firstMatch
        expectation(for: NSPredicate(format: "label == %@", "已点击，状态保留"), evaluatedWith: counter)
        waitForExpectations(timeout: 5)
        app.navigationBars.buttons["深浅色"].tap()
        XCTAssertEqual(counter.label, "已点击，状态保留")
        capture("ios-theme-dark")
        app.navigationBars.buttons["字号"].tap()
        app.swipeDown()
        XCTAssertTrue(title.waitForExistence(timeout: 5))
        XCTAssertGreaterThan(title.frame.height, initialHeight)
        capture("ios-theme-large")
    }

    @MainActor
    private func capture(_ name: String) {
        let attachment = XCTAttachment(screenshot: XCUIScreen.main.screenshot())
        attachment.name = name
        attachment.lifetime = .keepAlways
        add(attachment)
    }

    @MainActor
    func testHomeScrollAndTypedListInitialCells() {
        let app = XCUIApplication()
        app.launch()
        let scrollDemo = app.tables.cells.containing(.staticText, identifier: "独立 Scroll").firstMatch
        XCTAssertTrue(scrollDemo.waitForExistence(timeout: 5))
        capture("ios-home-scroll-entry")
        scrollDemo.tap()
        XCTAssertTrue(app.scrollViews["vertical"].waitForExistence(timeout: 5))
        XCTAssertTrue(app.scrollViews["horizontal"].exists)
        capture("ios-scroll-from-home")
        let vertical = app.scrollViews["vertical"]
        let horizontal = app.scrollViews["horizontal"]
        let firstRow = app.descendants(matching: .any)["text0"]
        let firstTile = app.descendants(matching: .any)["label0"]
        XCTAssertTrue(firstRow.isHittable)
        XCTAssertTrue(firstTile.isHittable)
        let verticalFrame = vertical.frame
        let horizontalFrame = horizontal.frame
        vertical.swipeUp()
        horizontal.swipeLeft()
        XCTAssertFalse(firstRow.isHittable)
        XCTAssertFalse(firstTile.isHittable)
        // Accessibility frame conversion can introduce subpixel floating-point roundoff after a swipe.
        for (actual, expected) in [(vertical.frame, verticalFrame), (horizontal.frame, horizontalFrame)] {
            XCTAssertEqual(actual.origin.x, expected.origin.x, accuracy: 1e-9)
            XCTAssertEqual(actual.origin.y, expected.origin.y, accuracy: 1e-9)
            XCTAssertEqual(actual.width, expected.width, accuracy: 1e-9)
            XCTAssertEqual(actual.height, expected.height, accuracy: 1e-9)
        }
        capture("ios-scroll-both-axes")
        app.navigationBars.buttons.element(boundBy: 0).tap()
        app.tables.cells.containing(.staticText, identifier: "类型化 List").firstMatch.tap()
        let list = app.collectionViews["feed"]
        XCTAssertTrue(list.waitForExistence(timeout: 5))
        let first = app.descendants(matching: .any)["feed/a/title/cell/root"]
        XCTAssertTrue(first.waitForExistence(timeout: 5))
        XCTAssertTrue(first.isHittable, "the first cell must appear without a scroll gesture")
        XCTAssertLessThanOrEqual(abs(first.frame.minY - list.frame.minY - 12), 1)
        XCTAssertEqual(first.label, "First title")
        capture("ios-typed-list-initial")
        app.navigationBars.buttons["重置"].tap()
        XCTAssertTrue(first.waitForExistence(timeout: 5))
        XCTAssertTrue(first.isHittable)
        XCTAssertLessThanOrEqual(abs(first.frame.minY - list.frame.minY - 12), 1)
        app.navigationBars.buttons.element(boundBy: 0).tap()
        app.tables.cells.containing(.staticText, identifier: "类型化 List").firstMatch.tap()
        XCTAssertTrue(first.waitForExistence(timeout: 5))
        XCTAssertTrue(first.isHittable)
        XCTAssertLessThanOrEqual(abs(first.frame.minY - list.frame.minY - 12), 1)
        capture("ios-typed-list-reenter")
    }

    @MainActor
    func testLongListSwipesToEndAndBack() {
        let app = XCUIApplication()
        app.launchArguments = ["--list-demo"]
        app.launch()
        let list = app.collectionViews["feed"]
        XCTAssertTrue(list.waitForExistence(timeout: 5))
        let last = app.descendants(matching: .any)["feed/119/title/cell/root"]
        for _ in 0..<24 {
            if last.exists, last.isHittable { break }
            list.swipeUp(velocity: .fast)
        }
        XCTAssertTrue(last.exists && last.isHittable, "the 120th row must be visible after real swipes")
        capture("ios-list-last-row")
        let first = app.descendants(matching: .any)["feed/0/note/cell/root"]
        for _ in 0..<24 {
            if first.exists, first.isHittable { break }
            list.swipeDown(velocity: .fast)
        }
        XCTAssertTrue(first.exists && first.isHittable)
        capture("ios-list-return-to-first")
    }

    @MainActor
    func testHorizontalImagesSwipesAndComplexListControls() {
        let app = XCUIApplication()
        app.launchArguments = ["--horizontal-list-demo"]
        app.launch()
        let list = app.collectionViews["feed"]
        XCTAssertTrue(list.waitForExistence(timeout: 5))
        let firstButton = app.buttons["feed/0/photo/cell/tap"]
        let secondButton = app.buttons["feed/1/photo/cell/tap"]
        XCTAssertTrue(firstButton.waitForExistence(timeout: 5))
        func waitForSelection(_ button: XCUIElement) {
            let selected = XCTNSPredicateExpectation(
                predicate: NSPredicate(format: "label == %@", "已选中"), object: button)
            XCTAssertEqual(XCTWaiter.wait(for: [selected], timeout: 5), .completed)
        }
        firstButton.tap()
        waitForSelection(firstButton)
        XCTAssertEqual(firstButton.label, "已选中")
        secondButton.tap()
        waitForSelection(secondButton)
        XCTAssertEqual(firstButton.label, "选中")
        XCTAssertEqual(secondButton.label, "已选中")
        capture("ios-horizontal-selection")
        for _ in 0..<15 { list.swipeLeft(velocity: .fast) }
        XCTAssertTrue(app.descendants(matching: .any)["feed/23/photo/cell/title"].waitForExistence(timeout: 5))
        capture("ios-horizontal-images-far")
        for _ in 0..<15 { list.swipeRight(velocity: .fast) }
        XCTAssertTrue(app.descendants(matching: .any)["feed/0/photo/cell/title"].waitForExistence(timeout: 5))
        XCTAssertEqual(firstButton.label, "选中")
        XCTAssertEqual(secondButton.label, "已选中")
        capture("ios-horizontal-images-return")
        app.terminate()
        app.launchArguments = ["--list-stress-demo"]
        app.launch()
        XCTAssertTrue(app.collectionViews["feed"].waitForExistence(timeout: 5))
        app.collectionViews["feed"].swipeUp()
        app.buttons["prepend"].tap()
        app.buttons["reorder"].tap()
        app.buttons["grow"].tap()
        XCTAssertTrue(app.collectionViews["feed"].cells.count > 0)
        capture("ios-list-stress-controls")
    }
}
