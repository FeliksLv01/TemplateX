import TemplateXApple
import UIKit

private func color(_ rgb: UInt32) -> UIColor {
    UIColor(
        red: CGFloat((rgb >> 16) & 255) / 255,
        green: CGFloat((rgb >> 8) & 255) / 255,
        blue: CGFloat(rgb & 255) / 255, alpha: 1)
}

@main
final class AppDelegate: UIResponder, UIApplicationDelegate {
    func application(
        _ application: UIApplication,
        configurationForConnecting connectingSceneSession: UISceneSession,
        options: UIScene.ConnectionOptions
    ) -> UISceneConfiguration {
        let configuration = UISceneConfiguration(name: "Default", sessionRole: connectingSceneSession.role)
        configuration.delegateClass = SceneDelegate.self
        return configuration
    }
}

final class SceneDelegate: UIResponder, UIWindowSceneDelegate {
    var window: UIWindow?

    func scene(
        _ scene: UIScene, willConnectTo session: UISceneSession,
        options connectionOptions: UIScene.ConnectionOptions
    ) {
        guard let windowScene = scene as? UIWindowScene else { return }
        let window = UIWindow(windowScene: windowScene)
        window.rootViewController = UINavigationController(rootViewController: CardController())
        window.makeKeyAndVisible()
        self.window = window
    }

    func sceneDidDisconnect(_ scene: UIScene) {
        for controller in (window?.rootViewController as? UINavigationController)?.viewControllers.compactMap({
            $0 as? CardController
        }) ?? [] {
            controller.shutdown()
        }
        window = nil
    }
}

final class CardController: UIViewController {
    private lazy var engine: TXAsyncDocumentEngine = {
        let engine = TXAsyncDocumentEngine()
        engine.onBatch = { [weak self] operations in
            guard let self else { return }
            try self.renderer.apply(operations)
            self.updateHostLayout()
            self.status.text = self.statusText
        }
        engine.onError = { [weak self] message in self?.status.text = message }
        return engine
    }()
    private var template: String?
    private var sampleName = "card"
    private let customComponents = TXNativeComponentRegistry()
    private let imageLoader = TXSDWebImageLoader()
    private lazy var renderer = TXNativeRenderer(
        host: card, engine: engine, imageLoader: imageLoader, components: customComponents)
    private lazy var scroll: UIScrollView = {
        let view = UIScrollView()
        view.alwaysBounceVertical = true
        return view
    }()
    private lazy var card: UIView = {
        let view = UIView()
        view.backgroundColor = .white
        view.layer.cornerRadius = 20
        return view
    }()
    private lazy var status: UILabel = {
        let label = UILabel()
        label.font = .systemFont(ofSize: 12)
        label.textColor = color(0x657970)
        label.textAlignment = .center
        label.numberOfLines = 2
        return label
    }()
    private var statusText: String {
        switch sampleName {
        case "view-text-image": "远程图片 · HTTPS 加载与动态替换"
        case "nested-events": "重叠点击测试 · 按钮右半区由兄弟 View 覆盖"
        case "rounded-card": "圆角裁剪内容 · 阴影保留在卡片外侧"
        case "border-radius": "View / Text / Image · 四边与四角"
        case "shadow-layers": "View / Image · 多层外阴影与内阴影"
        default: "Swift ↔ C++ · 增量 UI 操作\n刷新使用本地模拟数据"
        }
    }

    private func updatePreviewHostAppearance() {
        let roundedDemo = sampleName == "rounded-card" || sampleName == "border-radius" || sampleName == "shadow-layers"
        card.backgroundColor = roundedDemo ? .clear : .white
        card.layer.cornerRadius = roundedDemo ? 0 : 20
        card.clipsToBounds = false
    }

    override func viewDidLoad() {
        super.viewDidLoad()
        title = "TemplateX · iOS"
        view.backgroundColor = color(0xeef2ef)
        navigationItem.rightBarButtonItem = UIBarButtonItem(
            title: "重置", style: .plain, target: self, action: #selector(reset))
        navigationItem.leftBarButtonItem = UIBarButtonItem(
            title: "图片样例", style: .plain, target: self, action: #selector(toggleSample))
        view.addSubview(scroll)
        scroll.addSubview(card)
        scroll.addSubview(status)
        do {
            sampleName =
                ProcessInfo.processInfo.arguments.contains("--overlap-demo")
                ? "nested-events"
                : ProcessInfo.processInfo.arguments.contains("--border-demo")
                    ? "border-radius"
                    : ProcessInfo.processInfo.arguments.contains("--shadow-demo")
                        ? "shadow-layers"
                        : ProcessInfo.processInfo.arguments.contains("--rounded-demo")
                            ? "rounded-card"
                            : ProcessInfo.processInfo.arguments.contains("--image-demo") ? "view-text-image" : "card"
            updatePreviewHostAppearance()
            navigationItem.leftBarButtonItem?.title = sampleName == "card" ? "图片样例" : "卡片样例"
            guard let url = Bundle.main.url(forResource: sampleName, withExtension: "json") else {
                status.text = "缺少 \(sampleName).json"
                return
            }
            template = try String(contentsOf: url, encoding: .utf8)
            reset()
        } catch { status.text = error.localizedDescription }
    }

    override func viewDidLayoutSubviews() {
        super.viewDidLayoutSubviews()
        scroll.frame = view.bounds
        guard template != nil, view.bounds.width >= 192 else { return }
        engine.resize(min(520, view.bounds.width - 32))
    }

    func shutdown() {
        engine.close()
        renderer.close()
    }

    @objc private func toggleSample() {
        sampleName = sampleName == "card" ? "view-text-image" : "card"
        guard let url = Bundle.main.url(forResource: sampleName, withExtension: "json"),
            let content = try? String(contentsOf: url, encoding: .utf8)
        else {
            status.text = "缺少 \(sampleName).json"
            return
        }
        template = content
        updatePreviewHostAppearance()
        navigationItem.leftBarButtonItem?.title = sampleName == "card" ? "图片样例" : "卡片样例"
        reset()
    }

    @objc private func reset() {
        guard let template else { return }
        engine.load(template, width: view.bounds.width >= 192 ? min(520, view.bounds.width - 32) : 390)
    }

    private func updateHostLayout() {
        let width = renderer.size.width
        let height = renderer.size.height
        card.frame = CGRect(
            x: sampleName == "border-radius" ? 16 : (view.bounds.width - width) / 2,
            y: 20, width: width, height: height)
        if sampleName == "nested-events", let root = renderer.view(for: "root"),
            let button = renderer.view(for: "inner-button"), let sibling = renderer.view(for: "second")
        {
            let frame = button.convert(button.bounds, to: root)
            sibling.frame = CGRect(x: frame.midX, y: frame.minY, width: frame.width / 2, height: frame.height)
        }
        status.frame = CGRect(x: 16, y: height + 36, width: view.bounds.width - 32, height: 44)
        status.text = statusText
        scroll.contentSize = CGSize(width: view.bounds.width, height: height + 100)
    }
}
