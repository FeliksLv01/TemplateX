import CoreGraphics

struct TXRadiusLength {
    let value: CGFloat
    let percent: Bool

    func resolve(_ dimension: CGFloat) -> CGFloat {
        percent ? dimension * value / 100 : value
    }
}

struct TXCornerRadius {
    let horizontal: TXRadiusLength
    let vertical: TXRadiusLength
}

struct TXShadowLayer {
    let x: CGFloat
    let y: CGFloat
    let blur: CGFloat
    let spread: CGFloat
    let inset: Bool
    let color: String
}

private func txNumber(_ value: TXJSONValue?) -> CGFloat? {
    if case .number(let number)? = value { return CGFloat(number) }
    return nil
}

private func txString(_ value: TXJSONValue?) -> String? {
    if case .string(let string)? = value { return string }
    return nil
}

private func txItems(_ value: TXJSONValue?) -> [TXJSONValue]? {
    guard let value else { return nil }
    if case .array(let items) = value { return items }
    return [value]
}

private func txExpand<T>(_ values: [T]?) -> [T]? {
    guard let values, !values.isEmpty else { return nil }
    switch values.count {
    case 1: return Array(repeating: values[0], count: 4)
    case 2: return [values[0], values[1], values[0], values[1]]
    case 3: return [values[0], values[1], values[2], values[1]]
    default: return Array(values.prefix(4))
    }
}

private func txLength(_ value: TXJSONValue) -> TXRadiusLength? {
    if case .number(let number) = value { return TXRadiusLength(value: CGFloat(number), percent: false) }
    if case .string(let string) = value, string.hasSuffix("%"), let percent = Double(string.dropLast()) {
        return TXRadiusLength(value: CGFloat(percent), percent: true)
    }
    return nil
}

func txParseCornerRadius(_ value: TXJSONValue?) -> TXCornerRadius? {
    guard let value else { return nil }
    if case .array(let pair) = value, pair.count == 2,
        let horizontal = txLength(pair[0]), let vertical = txLength(pair[1])
    {
        return TXCornerRadius(horizontal: horizontal, vertical: vertical)
    }
    guard let length = txLength(value) else { return nil }
    return TXCornerRadius(horizontal: length, vertical: length)
}

func txParseCornerRadii(_ value: TXJSONValue?) -> [TXCornerRadius]? {
    guard let items = txItems(value), items.count <= 4 else { return nil }
    let parsed = items.compactMap { txParseCornerRadius($0) }
    return parsed.count == items.count ? txExpand(parsed) : nil
}

func txParseEdgeNumbers(_ value: TXJSONValue?) -> [CGFloat]? {
    guard let items = txItems(value), items.count <= 4 else { return nil }
    let parsed = items.compactMap { txNumber($0) }
    return parsed.count == items.count ? txExpand(parsed) : nil
}

func txParseEdgeStrings(_ value: TXJSONValue?) -> [String]? {
    guard let items = txItems(value), items.count <= 4 else { return nil }
    let parsed = items.compactMap { txString($0) }
    return parsed.count == items.count ? txExpand(parsed) : nil
}

func txParseOptionalNumber(_ value: TXJSONValue?) -> CGFloat? { txNumber(value) }
func txParseOptionalString(_ value: TXJSONValue?) -> String? { txString(value) }

func txParseShadowLayers(_ value: TXJSONValue?) -> [TXShadowLayer]? {
    guard case .array(let items)? = value else { return nil }
    let parsed = items.compactMap { item -> TXShadowLayer? in
        guard case .array(let tuple) = item, tuple.count == 6,
            let x = txNumber(tuple[0]), let y = txNumber(tuple[1]),
            let blur = txNumber(tuple[2]), let spread = txNumber(tuple[3]),
            let option = txNumber(tuple[4]), let color = txString(tuple[5])
        else { return nil }
        return TXShadowLayer(x: x, y: y, blur: blur, spread: spread, inset: option == 1, color: color)
    }
    return parsed.count == items.count ? parsed : nil
}
