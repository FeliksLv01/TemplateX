import Foundation

@_implementationOnly import TemplateXCore

private enum BatchError: Error {
    case invalidValue, invalidOperation
}

private func string(_ text: TXAppleString) -> String {
    String(decoding: UnsafeBufferPointer(start: text.bytes, count: text.count), as: UTF8.self)
}

private struct ValueReader {
    let records: UnsafeBufferPointer<TXAppleValue>
    var index: Int

    mutating func read() throws -> TXJSONValue {
        guard records.indices.contains(index) else { throw BatchError.invalidValue }
        let record = records[index]
        index += 1
        switch record.kind {
        case TXAppleNull: return .null
        case TXAppleBool: return .boolean(record.number != 0)
        case TXAppleNumber: return .number(record.number)
        case TXAppleText: return .string(string(record.text))
        case TXAppleArray:
            var values: [TXJSONValue] = []
            values.reserveCapacity(record.children)
            for _ in 0..<record.children { values.append(try read()) }
            return .array(values)
        case TXAppleObject:
            var values = [String: TXJSONValue](minimumCapacity: record.children)
            for _ in 0..<record.children {
                guard records.indices.contains(index) else { throw BatchError.invalidValue }
                let key = string(records[index].key)
                values[key] = try read()
            }
            return .object(values)
        default: throw BatchError.invalidValue
        }
    }
}

// A native scalar is read directly by the generated typed setter. Composite
// records have already been walked before entering the property update.
enum TXPropertyInput {
    case owned(TXJSONValue?)
    case native(TXAppleValue)

    var text: String? {
        switch self {
        case .native(let value) where value.kind == TXAppleText: return string(value.text)
        case .owned(.string(let text)): return text
        default: return nil
        }
    }
    var number: Double? {
        switch self {
        case .native(let value) where value.kind == TXAppleNumber: return value.number
        case .owned(.number(let number)): return number
        default: return nil
        }
    }
    var boolean: Bool? {
        switch self {
        case .native(let value) where value.kind == TXAppleBool: return value.number != 0
        case .owned(.boolean(let flag)): return flag
        default: return nil
        }
    }
    var json: TXJSONValue? {
        switch self {
        case .owned(let value): return value
        case .native(let record):
            switch record.kind {
            case TXAppleText: return .string(string(record.text))
            case TXAppleNumber: return .number(record.number)
            case TXAppleBool: return .boolean(record.number != 0)
            default: return .null
            }
        }
    }
}

enum TXNativeBatch {
    static func operations(
        _ operations: UnsafeBufferPointer<TXAppleOp>, values: UnsafeBufferPointer<TXAppleValue>
    ) throws -> [TXRenderOperation] {
        try operations.map { try operation($0, values: values) }
    }

    static func property(_ op: TXAppleOp, values: UnsafeBufferPointer<TXAppleValue>) throws
        -> (String, TXRenderOperation.Domain, String, TXPropertyInput)
    {
        let input: TXPropertyInput
        if !op.hasValue {
            input = .owned(nil)
        } else {
            guard values.indices.contains(op.index) else { throw BatchError.invalidValue }
            let record = values[op.index]
            switch record.kind {
            case TXAppleNull, TXAppleBool, TXAppleNumber, TXAppleText: input = .native(record)
            default:
                var reader = ValueReader(records: values, index: op.index)
                input = .owned(try reader.read())
            }
        }
        return (string(op.id), op.style ? .style : .props, string(op.argument), input)
    }

    static func operation(_ op: TXAppleOp, values: UnsafeBufferPointer<TXAppleValue>) throws -> TXRenderOperation {
        switch op.kind {
        case TXAppleCreate: return .create(string(op.id), string(op.argument))
        case TXAppleProperty:
            let (id, domain, name, input) = try property(op, values: values)
            return .property(id, domain, name, input.json)
        case TXAppleEvent: return .event(string(op.id), string(op.argument))
        case TXAppleInsert: return .insert(string(op.id), string(op.argument), op.index)
        case TXAppleRemove: return .remove(string(op.id), string(op.argument))
        case TXAppleDelete: return .delete(string(op.id))
        case TXAppleRoot: return .root(string(op.id))
        case TXAppleLayout:
            return .layout(
                string(op.id),
                CGRect(
                    x: CGFloat(op.x), y: CGFloat(op.y),
                    width: CGFloat(op.width), height: CGFloat(op.height)))
        case TXAppleSize: return .size(CGSize(width: CGFloat(op.width), height: CGFloat(op.height)))
        default: throw BatchError.invalidOperation
        }
    }
}
