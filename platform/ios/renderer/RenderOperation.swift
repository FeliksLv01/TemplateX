import Foundation

public enum RenderOperation: Decodable {
    public enum Domain: String, Decodable { case props, style }
    case create(String, String)
    case property(String, Domain, String, TemplateJSONValue?)
    case event(String, String)
    case insert(String, String, Int)
    case remove(String, String)
    case delete(String)
    case root(String)
    case layout(String, CGRect)
    case size(CGSize)

    private enum Op: String { case create, property, event, insert, remove, delete, root, layout, size }

    private enum Keys: String, CodingKey {
        case op, id, type, domain, name, value, remove, handle, parent, child, index, x, y, width, height
    }

    public init(from decoder: Decoder) throws {
        let fields = try decoder.container(keyedBy: Keys.self)
        func string(_ key: Keys) throws -> String { try fields.decode(String.self, forKey: key) }
        func number(_ key: Keys) throws -> CGFloat { try fields.decode(CGFloat.self, forKey: key) }
        switch Op(rawValue: try string(.op)) {
        case .create: self = .create(try string(.id), try string(.type))
        case .property:
            // decode(), not decodeIfPresent(): JSON null is a value, not removal.
            let value: TemplateJSONValue? =
                try fields.decode(Bool.self, forKey: .remove)
                ? nil : fields.decode(TemplateJSONValue.self, forKey: .value)
            self = .property(try string(.id), try fields.decode(Domain.self, forKey: .domain), try string(.name), value)
        case .event: self = .event(try string(.id), try string(.handle))
        case .insert:
            self = .insert(try string(.parent), try string(.child), try fields.decode(Int.self, forKey: .index))
        case .remove: self = .remove(try string(.parent), try string(.child))
        case .delete: self = .delete(try string(.id))
        case .root: self = .root(try string(.id))
        case .layout:
            self = .layout(
                try string(.id),
                CGRect(x: try number(.x), y: try number(.y), width: try number(.width), height: try number(.height)))
        case .size: self = .size(CGSize(width: try number(.width), height: try number(.height)))
        case nil:
            throw DecodingError.dataCorruptedError(
                forKey: .op, in: fields, debugDescription: "Unknown renderer operation")
        }
    }
}
