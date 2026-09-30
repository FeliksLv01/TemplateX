import CoreGraphics

final class TXRenderNode {
    let id: String
    let type: String
    var props: [String: TXJSONValue] = [:]
    var style: [String: TXJSONValue] = [:]
    var event = ""
    var parent: String?
    var children: [String] = []
    var frame = CGRect.zero
    var typed = TXGeneratedNodeProperties()

    init(_ id: String, _ type: String) {
        self.id = id
        self.type = type
    }

    @discardableResult
    func applyProperty(_ domain: TXRenderOperation.Domain, name: String, value: TXJSONValue?) -> TXGeneratedUpdate? {
        if domain == .props { props[name] = value } else { style[name] = value }
        return typed.apply(type, domain: domain, name: name, value: value)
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

    func debugSnapshot() -> TXDocumentSnapshot.Node {
        TXDocumentSnapshot.Node(
            id: id, type: type, text: string("text", in: props) ?? "", action: event,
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
