import Foundation

public enum TXJSONValue: Decodable {
    case string(String)
    case number(Double)
    case boolean(Bool)
    case object([String: TXJSONValue])
    case array([TXJSONValue])
    case null

    public init(from decoder: Decoder) throws {
        let value = try decoder.singleValueContainer()
        if value.decodeNil() {
            self = .null
        } else if let bool = try? value.decode(Bool.self) {
            self = .boolean(bool)
        } else if let number = try? value.decode(Double.self) {
            self = .number(number)
        } else if let string = try? value.decode(String.self) {
            self = .string(string)
        } else if let object = try? value.decode([String: TXJSONValue].self) {
            self = .object(object)
        } else {
            self = .array(try value.decode([TXJSONValue].self))
        }
    }
}
