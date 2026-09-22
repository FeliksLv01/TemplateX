import UIKit
import TemplateXApple

private func color(_ rgb: UInt32) -> UIColor {
    UIColor(red: CGFloat((rgb >> 16) & 255) / 255,
            green: CGFloat((rgb >> 8) & 255) / 255,
            blue: CGFloat(rgb & 255) / 255, alpha: 1)
}

@main
final class AppDelegate: UIResponder, UIApplicationDelegate {
    func application(_ application: UIApplication,
                     configurationForConnecting connectingSceneSession: UISceneSession,
                     options: UIScene.ConnectionOptions) -> UISceneConfiguration {
        let configuration = UISceneConfiguration(name: "Default", sessionRole: connectingSceneSession.role)
        configuration.delegateClass = SceneDelegate.self
        return configuration
    }
}

final class SceneDelegate: UIResponder, UIWindowSceneDelegate {
    var window: UIWindow?

    func scene(_ scene: UIScene, willConnectTo session: UISceneSession,
               options connectionOptions: UIScene.ConnectionOptions) {
        guard let windowScene = scene as? UIWindowScene else { return }
        let window = UIWindow(windowScene: windowScene)
        window.rootViewController = UINavigationController(rootViewController: CardController())
        window.makeKeyAndVisible()
        self.window = window
    }

    func sceneDidDisconnect(_ scene: UIScene) {
        (window?.rootViewController as? UINavigationController)?
            .viewControllers.compactMap { $0 as? CardController }.forEach { $0.shutdown() }
        window = nil
    }
}

final class CardController: UIViewController {
    private lazy var engine: AsyncCardEngine = {
        let engine = AsyncCardEngine()
        engine.onSnapshot = { [weak self] snapshot in self?.apply(snapshot) }
        engine.onError = { [weak self] message in self?.status.text = message }
        return engine
    }()
    private var template: String?
    private var views: [String: UIView] = [:]
    private var eventHandles: [String: String] = [:]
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

    override func viewDidLoad() {
        super.viewDidLoad()
        title = "TemplateX · iOS"
        view.backgroundColor = color(0xeef2ef)
        navigationItem.rightBarButtonItem = UIBarButtonItem(title: "重置", style: .plain, target: self, action: #selector(reset))
        view.addSubview(scroll)
        scroll.addSubview(card)
        scroll.addSubview(status)
        do {
            guard let url = Bundle.main.url(forResource: "card", withExtension: "json") else {
                status.text = "缺少 card.json"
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

    func shutdown() { engine.close() }

    @objc private func reset() {
        guard let template else { return }
        engine.load(template, width: view.bounds.width >= 192 ? min(520, view.bounds.width - 32) : 390)
    }

    @objc private func tap(_ button: UIButton) {
        guard let id = button.accessibilityIdentifier, let handle = eventHandles[id] else { return }
        engine.dispatch(handle)
    }

    private func apply(_ snapshot: CardSnapshot) {
        guard template != nil, view.bounds.width >= 192 else { return }
            let width = min(520, view.bounds.width - 32)
            var present = Set<String>()
            for node in snapshot.nodes {
                let isButton = node.type == "Button"
                let isText = node.type == "Text"
                guard isButton || isText || node.id.hasSuffix("/row") else { continue }
                present.insert(node.id)
                let child: UIView
                if let existing = views[node.id] {
                    child = existing
                } else {
                    if isButton {
                        let button = UIButton(type: .system)
                        button.addTarget(self, action: #selector(tap(_:)), for: .touchUpInside)
                        child = button
                    } else {
                        child = isText ? NativeTextView() : UIView()
                    }
                    child.accessibilityIdentifier = node.id
                    views[node.id] = child
                    card.addSubview(child)
                }
                child.frame = CGRect(x: node.x, y: node.y, width: node.width, height: node.height)
                if let label = child as? NativeTextView {
                    label.configure(node)
                } else if let button = child as? UIButton {
                    eventHandles[node.id] = node.action
                    button.isEnabled = !node.disabled && !node.action.isEmpty
                    button.setTitle(node.text, for: .normal)
                    button.titleLabel?.font = .systemFont(ofSize: node.fontSize, weight: node.fontWeight == 700 ? .bold : .regular)
                    button.setTitleColor(node.id == "refresh" ? color(0x245d4c) : .white, for: .normal)
                    button.backgroundColor = color(node.id == "refresh" ? 0xe9eee9 : 0x245d4c)
                    button.layer.cornerRadius = 10
                } else {
                    child.backgroundColor = color(0xf2f5f1)
                    child.layer.cornerRadius = 12
                }
            }
            for id in Array(views.keys) where !present.contains(id) {
                views.removeValue(forKey: id)?.removeFromSuperview()
                eventHandles.removeValue(forKey: id)
            }
            card.frame = CGRect(x: (view.bounds.width - width) / 2, y: 20, width: width, height: snapshot.height)
            status.frame = CGRect(x: 16, y: snapshot.height + 36, width: view.bounds.width - 32, height: 44)
            status.text = "Swift ↔ C++ · Yoga · 数据版本 \(snapshot.revision)\n刷新使用本地模拟数据"
            scroll.contentSize = CGSize(width: view.bounds.width, height: snapshot.height + 100)
    }
}
