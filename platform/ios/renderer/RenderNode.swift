import CoreGraphics

struct ListItem: Equatable {
    let id: String
    let key: String
    let type: String
    let estimatedHeight: CGFloat
    let estimatedWidth: CGFloat
    let fullSpan: Bool
}

enum InternalProperty: String { case longPressAction, virtualList, listItems }

final class RenderNode {
    let componentType: ComponentType?
    let id: String
    let type: String
    var props: [String: TemplateJSONValue] = [:]
    var style: [String: TemplateJSONValue] = [:]
    var event = ""
    var longPressEvent = ""
    var parent: String?
    var children: [String] = []
    var frame = CGRect.zero
    var typed = GeneratedNodeProperties()
    var virtualList = false
    var listItems: [ListItem] = []

    init(_ id: String, _ type: String) {
        self.id = id
        self.type = type
        componentType = ComponentType(rawValue: type)
    }

    @discardableResult
    func applyProperty(_ domain: RenderOperation.Domain, name: String, input: PropertyInput, retainRaw: Bool)
        -> GeneratedUpdate?
    {
        if retainRaw {
            if domain == .props { props[name] = input.json } else { style[name] = input.json }
        }
        if componentType == .list && domain == .props {
            if name == InternalProperty.virtualList.rawValue {
                virtualList = input.boolean ?? false
            } else if name == InternalProperty.listItems.rawValue {
                if case .array(let rows)? = input.json {
                    listItems = rows.compactMap { row -> ListItem? in
                        guard case .object(let fields) = row,
                            case .string(let id)? = fields["id"],
                            case .string(let key)? = fields["key"],
                            case .string(let type)? = fields["type"]
                        else { return nil }
                        let height: CGFloat
                        let width: CGFloat
                        if case .number(let value)? = fields["estimatedHeight"] {
                            height = CGFloat(value)
                        } else {
                            height = 44
                        }
                        if case .number(let value)? = fields["estimatedWidth"] {
                            width = CGFloat(value)
                        } else {
                            width = 44
                        }
                        let fullSpan: Bool
                        if case .boolean(let value)? = fields["fullSpan"] {
                            fullSpan = value
                        } else {
                            fullSpan = false
                        }
                        return ListItem(
                            id: id, key: key, type: type, estimatedHeight: height, estimatedWidth: width,
                            fullSpan: fullSpan)
                    }
                } else {
                    listItems = []
                }
            }
        }
        return typed.apply(type, domain: domain, name: name, value: input)
    }

    func string(_ name: String, in values: [String: TemplateJSONValue]) -> String? {
        if case .string(let value)? = values[name] { return value }
        return nil
    }

    func number(_ name: String, default fallback: CGFloat) -> CGFloat {
        if case .number(let value)? = style[name] { return CGFloat(value) }
        return fallback
    }

    var componentInput: TemplateComponentInput {
        makeComponentInput()
    }

    func makeComponentInput(
        changedProps: Set<String> = [],
        emitEvent: @escaping @MainActor (String, [String: Any]) -> Void = { _, _ in }
    ) -> TemplateComponentInput {
        TemplateComponentInput(
            id: id, type: type, props: props, changedProps: changedProps, style: style, frame: frame, event: event,
            catalogProps: txCatalogProps(type, typed), emitEvent: emitEvent)
    }

    func debugSnapshot() -> TemplateRenderSnapshot.Node {
        TemplateRenderSnapshot.Node(
            id: id, type: type, text: string("text", in: props) ?? "",
            longPressAction: longPressEvent.isEmpty ? nil : longPressEvent, action: event,
            disabled: typed.disabled, fontSize: number("fontSize", default: 15),
            fontWeight: Int(number("fontWeight", default: 400)), maxLines: Int(number("maxLines", default: 0)),
            textAlign: string("textAlign", in: style), lineHeight: number("lineHeight", default: 0),
            letterSpacing: number("letterSpacing", default: 0), padding: number("padding", default: 0),
            url: string("url", in: props), description: string("description", in: props),
            fit: string("fit", in: props), placeholder: string("placeholder", in: props),
            backgroundColor: string("backgroundColor", in: style), color: string("color", in: style),
            props: props, x: frame.minX, y: frame.minY, width: frame.width, height: frame.height)
    }
}
