import UIKit

@MainActor
final class TXTemplateRender {
    private let engine: TXTemplateEngine
    private let renderer: TXNativeRenderer
    private let components: TXNativeComponentRegistry
    private var pendingTemplate: String?
    private var pendingPatches: [String] = []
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
        engine.onBatch = { [weak self] operations in
            guard let self, !self.isClosed else { return }
            try self.renderer.apply(operations)
            self.onRendered?(self.size)
        }
        engine.onError = { [weak self] message in
            guard let self else { return }
            if self.isClosed { self.renderer.close() }
            self.onError?(message)
        }
    }

    func loadTemplate(_ input: String, width: CGFloat) {
        guard !isClosed else { return }
        pendingTemplate = input
        pendingPatches.removeAll()
        resize(width)
    }

    func updateData(_ patch: String) {
        guard !isClosed else { return }
        if pendingTemplate != nil {
            pendingPatches.append(patch)
        } else if hasTemplate {
            engine.updateData(patch)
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
            engine.load(input, width: width)
            let patches = pendingPatches
            pendingPatches.removeAll()
            for patch in patches { engine.updateData(patch) }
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
        pendingPatches.removeAll()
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
