@_spi(Testing) import TemplateX
import UIKit
import XCTest

@testable import TemplateXDemo

@MainActor
private final class BenchmarkImageLoader: TemplateImageLoader {
    func load(_ url: String, completion: @escaping @MainActor (UIImage?) -> Void) -> TemplateImageLoadTask? { nil }
}

final class ThemeBenchmarkTests: XCTestCase {
    @MainActor
    func testThemeViewBenchmark() async throws {
        let provider = ExampleThemeTokenProvider.shared
        let old = TemplateConfiguration.themeTokenProvider
        defer { try? TemplateConfiguration.configure(themeTokenProvider: old) }
        provider.isDark = true
        provider.scale = 1.25
        try TemplateConfiguration.configure(themeTokenProvider: provider)
        let url = try XCTUnwrap(Bundle.main.url(forResource: "theme", withExtension: "json"))
        let input = String(
            decoding: try JSONSerialization.data(
                withJSONObject: JSONSerialization.jsonObject(with: Data(contentsOf: url)), options: [.sortedKeys]),
            as: UTF8.self)
        let tokens = try JSONSerialization.jsonObject(with: JSONEncoder().encode(provider.snapshot())) as! [String: Any]
        func resolve(_ value: Any) -> Any {
            if let text = value as? String, text.hasPrefix("${theme."), text.hasSuffix("}") {
                return text.dropFirst(8).dropLast().split(separator: ".").reduce(tokens as Any) {
                    ($0 as! [String: Any])[String($1)]!
                }
            }
            if let object = value as? [String: Any] { return object.mapValues(resolve) }
            if let array = value as? [Any] { return array.map(resolve) }
            return value
        }
        let literal = String(
            decoding: try JSONSerialization.data(
                withJSONObject: resolve(JSONSerialization.jsonObject(with: Data(input.utf8)))), as: UTF8.self)
        var samples: [String: [Double]] = [:]
        func now() -> Double { Double(DispatchTime.now().uptimeNanoseconds) / 1_000_000 }
        func record(_ name: String, _ elapsed: Double, _ iteration: Int) {
            if iteration >= 10 { samples[name, default: []].append(elapsed) }
        }
        for i in 0..<70 {
            for (name, source)
                in (i.isMultiple(of: 2)
                ? [("expression", input), ("literal", literal)] : [("literal", literal), ("expression", input)])
            {
                let begin = now()
                let instance = TemplateSynchronousEngine()
                try instance.load(source)
                record("load_" + name, now() - begin, i)
                let renderBegin = now()
                let result = try instance.render(width: 390)
                XCTAssertEqual(result.nodes.count, 19)
                record("measure_layout_snapshot_" + name, now() - renderBegin, i)
                let host = UIView(frame: CGRect(x: 0, y: 0, width: 390, height: 1400))
                let start = now()
                let engine = TemplateEngine()
                let renderer = NativeRenderer(host: host, engine: engine, imageLoader: BenchmarkImageLoader())
                let done = expectation(description: name)
                engine.onError = {
                    XCTFail($0)
                    done.fulfill()
                }
                engine.onBatch = { operations in
                    let apply = now()
                    try renderer.apply(operations)
                    host.layoutIfNeeded()
                    record("apply_layout_" + name, now() - apply, i)
                    record("ready_" + name, now() - start, i)
                    done.fulfill()
                }
                engine.load(source, width: 390)
                await fulfillment(of: [done], timeout: 10)
                XCTAssertNotNil(renderer.view(for: "theme-title"))
                engine.close()
                renderer.close()
            }
        }
        let engine = TemplateEngine()
        let host = UIView(frame: CGRect(x: 0, y: 0, width: 390, height: 1400))
        let renderer = NativeRenderer(host: host, engine: engine, imageLoader: BenchmarkImageLoader())
        defer {
            engine.close()
            renderer.close()
        }
        var done = expectation(description: "mount")
        engine.onError = {
            XCTFail($0)
            done.fulfill()
        }
        engine.onBatch = { operations in
            try renderer.apply(operations)
            done.fulfill()
        }
        engine.load(input, width: 390)
        await fulfillment(of: [done], timeout: 10)
        for name in ["color", "font"] {
            for i in 0..<70 {
                done = expectation(description: name)
                let start = now()
                engine.onBatch = { operations in
                    let apply = now()
                    try renderer.apply(operations)
                    host.layoutIfNeeded()
                    record("apply_layout_" + name, now() - apply, i)
                    record("ready_" + name, now() - start, i)
                    done.fulfill()
                }
                if name == "color" { provider.isDark.toggle() } else { provider.scale = provider.scale == 1 ? 1.25 : 1 }
                try TemplateConfiguration.refreshTheme()
                await fulfillment(of: [done], timeout: 10)
            }
        }
        let summary = samples.mapValues { values -> [String: Double] in
            let sorted = values.sorted()
            return [
                "n": Double(values.count), "p50_ms": sorted[sorted.count / 2],
                "p95_ms": sorted[Int(Double(sorted.count - 1) * 0.95)],
                "mean_ms": values.reduce(0, +) / Double(values.count),
            ]
        }
        print(
            "THEME_BENCH_IOS "
                + String(
                    decoding: try JSONSerialization.data(withJSONObject: summary, options: [.sortedKeys]), as: UTF8.self
                ))
    }
}
