import TemplateX
import UIKit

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
        do { try TemplateConfiguration.configure(themeTokenProvider: ExampleThemeTokenProvider.shared) } catch {
            preconditionFailure("Example theme configuration failed: \(error)")
        }
        let window = UIWindow(windowScene: windowScene)
        let launchSamples = [
            ("--music-home-demo", "music-home"),
            ("--check-box-demo", "check-box"),
            ("--text-field-demo", "text-field"),
            ("--overlap-demo", "nested-events"), ("--border-demo", "border-radius"),
            ("--shadow-demo", "shadow-layers"), ("--rounded-demo", "rounded-card"),
            ("--image-demo", "view-text-image"), ("--scroll-demo", "scroll"),
            ("--list-stress-demo", "list-stress"), ("--list-demo", "virtual-list"),
            ("--horizontal-list-demo", "horizontal-list"), ("--theme-demo", "theme"),
        ]
        let direct = launchSamples.first { ProcessInfo.processInfo.arguments.contains($0.0) }
        window.rootViewController = UINavigationController(
            rootViewController: direct.map { CardController(sampleName: $0.1) } ?? DemoListController())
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
    private enum SampleInput {
        case json(String)
        case binary(Data, data: String)
    }
    private var template: SampleInput?
    private let sampleName: String
    private var viewportHeight: CGFloat = 0
    private var isFullPage: Bool { sampleName == "music-home" }
    private var previewWidth: CGFloat { isFullPage ? view.bounds.width : min(520, view.bounds.width - 32) }
    private var isListSample: Bool {
        ["music-home", "scroll", "list-stress", "typed-list", "virtual-list", "rich-list", "horizontal-list"].contains(
            sampleName)
    }
    init(sampleName: String) {
        self.sampleName = sampleName
        super.init(nibName: nil, bundle: nil)
    }
    required init?(coder: NSCoder) { fatalError("init(coder:) is unavailable") }
    private let customComponents = TemplateComponentRegistry()
    private let imageLoader = SDWebImageLoader()
    private lazy var scroll: UIScrollView = {
        let view = UIScrollView()
        view.alwaysBounceVertical = true
        return view
    }()

    private lazy var card: TemplateView = {
        let view = TemplateView(imageLoader: imageLoader, components: customComponents)
        view.onRendered = { [weak self] _ in
            guard let self else { return }
            self.updateHostLayout()
        }
        view.onError = { [weak self] message in self?.status.text = message }
        view.backgroundColor = .white
        return view
    }()

    private lazy var status: UILabel = {
        let label = UILabel()
        label.font = .systemFont(ofSize: 12)
        label.textColor = .secondaryLabel
        label.textAlignment = .center
        label.numberOfLines = 2
        return label
    }()

    private var statusText: String {
        switch sampleName {
        case "check-box": "点击切换勾选，或尝试外部全选和禁用。"
        case "text-field": "输入内容后，可在下方查看当前值；也可以尝试清空、禁用和只读。"
        case "theme": "Example · 全局主题配置 · 切换保留交互状态"
        case "view-text-image": "远程图片 · HTTPS 加载与动态替换"
        case "nested-events": "重叠点击测试 · 按钮右半区由兄弟 View 覆盖"
        case "rounded-card": "圆角裁剪内容 · 阴影保留在卡片外侧"
        case "border-radius": "View / Text / Image · 四边与四角"
        case "shadow-layers": "View / Image · 多层外阴影与内阴影"
        case "scroll": "固定视口内滚动 · 竖向内容与横向内容"
        case "list-stress": "120 行复杂 cell · 插入、倒序与动态行高"
        case "typed-list": "按 type 复用子组件 · 按需创建与相邻预载"
        case "virtual-list": "120 行长列表 · Core 窗口创建与滚动预载"
        case "rich-list": "复杂 cell · 远端图片、点击、嵌套、边框与阴影"
        case "music-home": ""
        case "horizontal-list": "横向列表 · 图片、点击与复用"
        default: "Swift ↔ C++ · 增量 UI 操作\n刷新使用本地模拟数据"
        }
    }

    private func updatePreviewHostAppearance() {
        let roundedDemo =
            sampleName == "rounded-card"
            || sampleName == "border-radius"
            || sampleName == "shadow-layers"
        card.backgroundColor = roundedDemo ? .clear : .white
        card.layer.cornerRadius = roundedDemo || isFullPage ? 0 : 20
        card.clipsToBounds = false
    }

    override func viewDidLoad() {
        super.viewDidLoad()
        title = DemoListController.samples.first { $0.name == sampleName }?.title ?? "TemplateX"
        view.backgroundColor = isFullPage ? .white : .systemGroupedBackground
        navigationItem.rightBarButtonItem = UIBarButtonItem(
            title: "重置", style: .plain, target: self, action: #selector(reset))
        if sampleName == "theme" {
            navigationItem.rightBarButtonItems = [
                UIBarButtonItem(title: "深浅色", style: .plain, target: self, action: #selector(toggleTheme)),
                UIBarButtonItem(title: "字号", style: .plain, target: self, action: #selector(toggleFont)),
            ]
        }

        if isListSample {
            view.addSubview(card)
            view.addSubview(status)
        } else {
            view.addSubview(scroll)
            scroll.addSubview(card)
            scroll.addSubview(status)
        }

        updatePreviewHostAppearance()
        loadSample()
    }

    private func loadSample() {
        do {
            func resource(_ ext: String) throws -> URL {
                guard let url = Bundle.main.url(forResource: sampleName, withExtension: ext) else {
                    throw CocoaError(.fileNoSuchFile, userInfo: [NSFilePathErrorKey: "\(sampleName).\(ext)"])
                }
                return url
            }
            if sampleName == "music-home" {
                template = .binary(
                    try Data(contentsOf: resource("txb")),
                    data: try String(contentsOf: resource("data.json"), encoding: .utf8))
            } else {
                template = .json(try String(contentsOf: resource("json"), encoding: .utf8))
            }
            reset()
        } catch { status.text = error.localizedDescription }
    }

    override func viewDidLayoutSubviews() {
        super.viewDidLayoutSubviews()
        if !isListSample { scroll.frame = view.bounds }
        guard template != nil, view.bounds.width >= 192 else { return }
        if isFullPage { updateViewportHeight() }
        let width = previewWidth
        if card.bounds.width != width {
            card.frame.size.width = width
            card.setNeedsLayout()
        }
    }

    override func viewDidDisappear(_ animated: Bool) {
        super.viewDidDisappear(animated)
        if isMovingFromParent { shutdown() }
    }

    func shutdown() {
        card.close()
    }

    @objc private func toggleTheme() {
        ExampleThemeTokenProvider.shared.isDark.toggle()
        do { try TemplateConfiguration.refreshTheme() } catch { status.text = error.localizedDescription }
    }

    @objc private func toggleFont() {
        ExampleThemeTokenProvider.shared.scale = ExampleThemeTokenProvider.shared.scale == 1 ? 1.25 : 1
        do { try TemplateConfiguration.refreshTheme() } catch { status.text = error.localizedDescription }
    }

    @objc private func reset() {
        guard let template else { return }
        if view.bounds.width >= 192 { card.frame.size.width = previewWidth }
        switch template {
        case .json(let json): card.loadTemplate(json)
        case .binary(let bytes, let data): card.loadBinaryTemplate(bytes, data: data)
        }
        viewportHeight = 0
        if isFullPage { updateViewportHeight() }
    }

    private func updateViewportHeight() {
        let height = max(0, view.bounds.height - view.safeAreaInsets.top)
        guard height > 0, height != viewportHeight else { return }
        viewportHeight = height
        card.updateData("{\"viewportHeight\":\(height)}")
    }

    private func updateHostLayout() {
        let width = card.renderedSize.width
        let height = card.renderedSize.height
        let top = isListSample ? view.safeAreaInsets.top + (isFullPage ? 0 : 16) : 20
        card.frame = CGRect(
            x: sampleName == "border-radius" ? 16 : (view.bounds.width - width) / 2,
            y: top, width: width, height: height)
        if sampleName == "nested-events", let root = card.view(for: "root"),
            let button = card.view(for: "inner-button"), let sibling = card.view(for: "second")
        {
            let frame = button.convert(button.bounds, to: root)
            sibling.frame = CGRect(x: frame.midX, y: frame.minY, width: frame.width / 2, height: frame.height)
        }
        status.frame = CGRect(x: 16, y: top + height + 16, width: view.bounds.width - 32, height: 44)
        status.text = statusText
        if !isListSample { scroll.contentSize = CGSize(width: view.bounds.width, height: height + 100) }
    }
}
