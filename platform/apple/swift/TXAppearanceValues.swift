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

private func txExpand<T>(_ values: [T]?) -> [T]? {
    guard let values, !values.isEmpty else { return nil }
    switch values.count {
    case 1: return Array(repeating: values[0], count: 4)
    case 2: return [values[0], values[1], values[0], values[1]]
    case 3: return [values[0], values[1], values[2], values[1]]
    default: return Array(values.prefix(4))
    }
}

private func txLength(_ input: TXPropertyInput) -> TXRadiusLength? {
    if let number = input.number { return TXRadiusLength(value: CGFloat(number), percent: false) }
    if let text = input.text, text.hasSuffix("%"), let percent = Double(text.dropLast()) {
        return TXRadiusLength(value: CGFloat(percent), percent: true)
    }
    return nil
}

func txParseCornerRadius(_ input: TXPropertyInput) -> TXCornerRadius? {
    if case .owned(.array(let pair)) = input, pair.count == 2,
        let horizontal = txLength(.owned(pair[0])), let vertical = txLength(.owned(pair[1]))
    {
        return TXCornerRadius(horizontal: horizontal, vertical: vertical)
    }
    guard let length = txLength(input) else { return nil }
    return TXCornerRadius(horizontal: length, vertical: length)
}

private func txEdges<T>(_ input: TXPropertyInput, parse: (TXPropertyInput) -> T?) -> [T]? {
    guard case .owned(.array(let items)) = input else {
        return parse(input).map { Array(repeating: $0, count: 4) }
    }
    guard items.count <= 4 else { return nil }
    let parsed = items.compactMap { parse(.owned($0)) }
    return parsed.count == items.count ? txExpand(parsed) : nil
}

func txParseCornerRadii(_ input: TXPropertyInput) -> [TXCornerRadius]? {
    txEdges(input, parse: txParseCornerRadius)
}

func txParseEdgeNumbers(_ input: TXPropertyInput) -> [CGFloat]? {
    txEdges(input) { $0.number.map { CGFloat($0) } }
}

func txParseEdgeStrings(_ input: TXPropertyInput) -> [String]? {
    txEdges(input) { $0.text }
}

func txParseShadowLayers(_ input: TXPropertyInput) -> [TXShadowLayer]? {
    guard case .owned(.array(let items)) = input else { return nil }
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
