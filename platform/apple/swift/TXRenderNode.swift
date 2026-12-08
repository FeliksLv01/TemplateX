import CoreGraphics

struct TXListItem: Equatable {
    let id: String
    let key: String
    let type: String
    let estimatedHeight: CGFloat
    let estimatedWidth: CGFloat
    let fullSpan: Bool
}

final class TXRenderNode {
    let id: String
    let type: String
    var props: [String: TXJSONValue] = [:]
    var style: [String: TXJSONValue] = [:]
    var event = ""
    var longPressEvent = ""
    var parent: String?
    var children: [String] = []
    var frame = CGRect.zero
    var typed = TXGeneratedNodeProperties()
    var virtualList = false
    var listItems: [TXListItem] = []

    init(_ id: String, _ type: String) {
        self.id = id
        self.type = type
    }

    @discardableResult
    func applyProperty(_ domain: TXRenderOperation.Domain, name: String, input: TXPropertyInput, retainRaw: Bool)
        -> TXGeneratedUpdate?
    {
        if retainRaw {
            if domain == .props { props[name] = input.json } else { style[name] = input.json }
        }
        if type == "List" && domain == .props {
            if name == "virtualList" {
                virtualList = input.boolean ?? false
            } else if name == "listItems" {
                if case .array(let rows)? = input.json {
                    listItems = rows.compactMap { row -> TXListItem? in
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
                        return TXListItem(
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

    func string(_ name: String, in values: [String: TXJSONValue]) -> String? {
        if case .string(let value)? = values[name] { return value }
        return nil
    }

    func number(_ name: String, default fallback: CGFloat) -> CGFloat {
        if case .number(let value)? = style[name] { return CGFloat(value) }
        return fallback
    }

    var componentInput: TXComponentInput {
        TXComponentInput(
            id: id, type: type, props: props, style: style, frame: frame, event: event,
            catalogProps: txCatalogProps(type, typed))
    }

    func debugSnapshot() -> TXRenderSnapshot.Node {
        TXRenderSnapshot.Node(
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
