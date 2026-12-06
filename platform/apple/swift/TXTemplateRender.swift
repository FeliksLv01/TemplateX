import UIKit

@MainActor
final class TXTemplateRender {
    private let engine: TXTemplateEngine
    private let renderer: TXNativeRenderer
    private let components: TXNativeComponentRegistry
    private var pendingTemplate: ((CGFloat, Bool) -> Void)?
    private enum Update {
        case patch(String)
        case listEdit(String)

        @MainActor func apply(to engine: TXTemplateEngine) {
            switch self {
            case .patch(let json): engine.updateData(json)
            case .listEdit(let json): engine.applyListEdit(json)
            }
        }
    }
    private var pendingUpdates: [Update] = []
    private var hasTemplate = false
    private var width: CGFloat?

    var onRendered: ((CGSize) -> Void)?
    var onError: ((String) -> Void)?
    var size: CGSize { renderer.size }
    var isClosed: Bool { engine.isClosed }

    init(host: UIView, imageLoader: TXImageLoader, components: TXNativeComponentRegistry?) {
        let engine = TXTemplateEngine()
        self.engine = engine
        self.components = components ?? TXNativeComponentRegistry()
        renderer = TXNativeRenderer(host: host, engine: engine, imageLoader: imageLoader, components: self.components)
        renderer.retainsSnapshotProperties = false
        engine.renderBatches(with: renderer) { [weak self] in
            guard let self, !self.isClosed else { return }
            self.onRendered?(self.size)
        }
        engine.onError = { [weak self] message in
            guard let self else { return }
            if self.isClosed { self.renderer.close() }
            self.onError?(message)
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
            update.apply(to: engine)
        } else {
            onError?("Load a template before updating data")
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
            input(width, patches.isEmpty)
            for update in patches { update.apply(to: engine) }
        } else if hasTemplate, self.width != width {
            self.width = width
            engine.resize(width)
        }
    }

    func registerComponent(_ manifest: String, factory: TXNativeComponentRegistry.Factory) throws {
        guard !isClosed else { throw closedError() }
        try components.register(manifest, with: engine, factory: factory)
    }

    func registerCatalogComponent(_ name: String, factory: TXNativeComponentRegistry.Factory) throws {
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
