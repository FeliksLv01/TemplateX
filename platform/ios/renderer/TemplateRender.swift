import UIKit

@MainActor
final class TemplateRender {
    let engine: TemplateEngine
    private let renderer: NativeRenderer
    private let components: TemplateComponentRegistry
    private var pendingTemplate: ((CGFloat, Bool) -> Void)?
    private enum Update {
        case patch(String)
        case listEdit(String)

        @MainActor func apply(to engine: TemplateEngine) {
            switch self {
            case .patch(let json): engine.updateData(json)
            case .listEdit(let json): engine.applyListEdit(json)
            }
        }
    }
    private var pendingUpdates: [Update] = []
    private var hasTemplate = false
    private var width: CGFloat?

    private var loadStart: CFTimeInterval?
    private var updateStart: CFTimeInterval?

    private func finishMetrics() {
        guard loadStart != nil || updateStart != nil else { return }
        let load = loadStart
        let update = updateStart
        loadStart = nil
        updateStart = nil
        guard let monitor = TemplateServiceCenter.shared.monitor else { return }
        let end = CACurrentMediaTime()
        if let load { monitor.onMetric(name: "template.load", durationMs: (end - load) * 1000, tags: [:]) }
        if let update { monitor.onMetric(name: "template.update", durationMs: (end - update) * 1000, tags: [:]) }
    }

    private func reportError(_ message: String) {
        loadStart = nil
        updateStart = nil
        TemplateServiceCenter.shared.monitor?.onError(domain: "render", message: message, context: [:])
        onError?(message)
    }

    private func apply(_ update: Update) {
        if updateStart == nil, TemplateServiceCenter.shared.monitor != nil { updateStart = CACurrentMediaTime() }
        update.apply(to: engine)
    }

    var onRendered: ((CGSize) -> Void)?
    var onError: ((String) -> Void)?
    var size: CGSize { renderer.size }
    var isClosed: Bool { engine.isClosed }

    init(host: UIView, imageLoader: TemplateImageLoader, components: TemplateComponentRegistry?) {
        let engine = TemplateEngine()
        self.engine = engine
        self.components = components ?? TemplateComponentRegistry()
        self.components.install(into: engine, inheriting: TemplateServiceCenter.shared.components)
        renderer = NativeRenderer(host: host, engine: engine, imageLoader: imageLoader, components: self.components)
        renderer.retainsSnapshotProperties = false
        engine.renderBatches(with: renderer) { [weak self] in
            guard let self, !self.isClosed else { return }
            self.finishMetrics()
            self.onRendered?(self.size)
        }
        engine.onError = { [weak self] message in
            guard let self else { return }
            if self.isClosed { self.renderer.close() }
            self.reportError(message)
        }
    }

    func loadTemplate(_ input: String, width: CGFloat, prefetchKey: String? = nil) {
        guard !isClosed else { return }
        pendingTemplate = { [engine] width, allow in
            engine.load(input, width: width, prefetchKey: prefetchKey, allowPrefetch: allow)
        }
        pendingUpdates.removeAll()
        resize(width)
    }

    func loadBinaryTemplate(_ template: Data, data: String, width: CGFloat, prefetchKey: String?) {
        guard !isClosed else { return }
        pendingTemplate = { [engine] width, allow in
            engine.loadBinary(template, data: data, width: width, prefetchKey: prefetchKey, allowPrefetch: allow)
        }
        pendingUpdates.removeAll()
        resize(width)
    }

    func updateData(_ patch: String) { submit(.patch(patch)) }
    func applyListEdit(_ edit: String) { submit(.listEdit(edit)) }

    private func submit(_ update: Update) {
        guard !isClosed else { return }
        if pendingTemplate != nil {
            pendingUpdates.append(update)
        } else if hasTemplate {
            apply(update)
        } else {
            reportError("Load a template before updating data")
        }
    }

    func resize(_ width: CGFloat) {
        guard !isClosed, width.isFinite, width > 0 else { return }
        if let input = pendingTemplate {
            pendingTemplate = nil
            self.width = width
            hasTemplate = true
            let patches = pendingUpdates
            pendingUpdates.removeAll()
            if TemplateServiceCenter.shared.monitor != nil { loadStart = CACurrentMediaTime() }
            input(width, patches.isEmpty)
            for update in patches where !isClosed { apply(update) }
        } else if hasTemplate, self.width != width {
            self.width = width
            engine.resize(width)
        }
    }

    func registerComponent(_ manifest: String, factory: TemplateComponentRegistry.Factory) throws {
        guard !isClosed else { throw closedError() }
        try components.register(manifest, with: engine, factory: factory)
    }

    func registerCatalogComponent(_ name: String, factory: TemplateComponentRegistry.Factory) throws {
        guard !isClosed else { throw closedError() }
        try components.registerCatalog(name, with: engine, factory: factory)
    }

    func view(for id: String) -> UIView? { renderer.view(for: id) }

    func close() {
        pendingTemplate = nil
        pendingUpdates.removeAll()
        onRendered = nil
        onError = nil
        engine.close()
        renderer.close()
    }

    private func closedError() -> NSError {
        NSError(domain: "TemplateX", code: 1, userInfo: [NSLocalizedDescriptionKey: "Template render is closed"])
    }

    deinit {
        MainActor.assumeIsolated { close() }
    }
}
