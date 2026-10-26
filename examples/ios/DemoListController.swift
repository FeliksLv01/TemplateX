import UIKit

final class DemoListController: UIViewController, UITableViewDataSource, UITableViewDelegate {
    struct Sample {
        let name: String
        let title: String
        let detail: String
    }

    static let samples: [Sample] = [
        .init(name: "check-box", title: "CheckBox · 圆形与方形", detail: "勾选、半选、禁用与状态同步"),
        Sample(name: "text-field", title: "单行输入", detail: "状态同步、中文输入与外部赋值"),
        .init(name: "meal-order", title: "订餐推荐 · 新引擎", detail: "JSON 日期选择、横向餐品与预订状态"),
        .init(name: "meal-pickup", title: "取餐卡 · 新引擎", detail: "JSON 图片、半透明遮罩与状态切换"),
        .init(name: "card", title: "Daily Brief", detail: "状态、表达式与事件更新"),
        .init(name: "list-stress", title: "List 更新与尺寸", detail: "120 行图片、插入、倒序、动态行高"),
        .init(name: "scroll", title: "独立 Scroll", detail: "固定视口、双向滚动与嵌套内容"),
        .init(name: "typed-list", title: "类型化 List", detail: "按 type 绑定子组件"),
        .init(name: "virtual-list", title: "长列表与预载", detail: "120 行滚动，按窗口创建 cell"),
        .init(name: "rich-list", title: "复杂 List", detail: "远端图片、点击、嵌套、边框与阴影"),
        .init(name: "horizontal-list", title: "横向 List", detail: "横向滚动、图片与 cell 复用"),
        .init(name: "view-text-image", title: "图片", detail: "远程加载、占位与动态替换"),
        .init(name: "nested-events", title: "嵌套事件", detail: "捕获、冒泡与命中区域"),
        .init(name: "rounded-card", title: "圆角卡片", detail: "裁剪与阴影"),
        .init(name: "border-radius", title: "边框与圆角", detail: "四边与四角"),
        .init(name: "theme", title: "Hi 主题色与字号", detail: "全局注入、深浅色切换与字体重布局"),
        .init(name: "shadow-layers", title: "多层阴影", detail: "外阴影与内阴影"),
    ]

    private lazy var list: UITableView = {
        let view = UITableView(frame: .zero, style: .insetGrouped)
        view.dataSource = self
        view.delegate = self
        view.rowHeight = 68
        return view
    }()

    override func viewDidLoad() {
        super.viewDidLoad()
        title = "TemplateX 示例"
        view.backgroundColor = UIColor.systemGroupedBackground
        view.addSubview(list)
    }

    override func viewDidLayoutSubviews() {
        super.viewDidLayoutSubviews()
        list.frame = view.bounds
    }

    func tableView(_ tableView: UITableView, numberOfRowsInSection section: Int) -> Int {
        Self.samples.count
    }

    func tableView(_ tableView: UITableView, cellForRowAt indexPath: IndexPath) -> UITableViewCell {
        let cell =
            tableView.dequeueReusableCell(withIdentifier: "sample")
            ?? UITableViewCell(style: .subtitle, reuseIdentifier: "sample")
        let sample = Self.samples[indexPath.row]
        cell.textLabel?.text = sample.title
        cell.detailTextLabel?.text = sample.detail
        cell.accessoryType = .disclosureIndicator
        return cell
    }

    func tableView(_ tableView: UITableView, didSelectRowAt indexPath: IndexPath) {
        tableView.deselectRow(at: indexPath, animated: true)
        navigationController?.pushViewController(
            CardController(sampleName: Self.samples[indexPath.row].name), animated: true)
    }
}
