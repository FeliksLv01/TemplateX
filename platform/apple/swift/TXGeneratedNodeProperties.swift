import CoreGraphics

enum TXGeneratedUpdate {
    case none, component, appearance, interaction, componentAndAppearance
}

struct TXGeneratedViewProperties {
    let padding: CGFloat
    let gap: CGFloat
    let overflow: String
    let backgroundColor: String
    let borderRadius: [TXCornerRadius]?
    let borderTopLeftRadius: TXCornerRadius?
    let borderTopRightRadius: TXCornerRadius?
    let borderBottomRightRadius: TXCornerRadius?
    let borderBottomLeftRadius: TXCornerRadius?
    let borderWidth: [CGFloat]?
    let borderTopWidth: CGFloat?
    let borderRightWidth: CGFloat?
    let borderBottomWidth: CGFloat?
    let borderLeftWidth: CGFloat?
    let borderColor: [String]?
    let borderTopColor: String?
    let borderRightColor: String?
    let borderBottomColor: String?
    let borderLeftColor: String?
    let borderStyle: [String]?
    let borderTopStyle: String?
    let borderRightStyle: String?
    let borderBottomStyle: String?
    let borderLeftStyle: String?
    let boxShadow: [TXShadowLayer]?
}

struct TXGeneratedRowProperties {
    let padding: CGFloat
    let gap: CGFloat
    let overflow: String
    let backgroundColor: String
    let borderRadius: [TXCornerRadius]?
    let borderTopLeftRadius: TXCornerRadius?
    let borderTopRightRadius: TXCornerRadius?
    let borderBottomRightRadius: TXCornerRadius?
    let borderBottomLeftRadius: TXCornerRadius?
    let borderWidth: [CGFloat]?
    let borderTopWidth: CGFloat?
    let borderRightWidth: CGFloat?
    let borderBottomWidth: CGFloat?
    let borderLeftWidth: CGFloat?
    let borderColor: [String]?
    let borderTopColor: String?
    let borderRightColor: String?
    let borderBottomColor: String?
    let borderLeftColor: String?
    let borderStyle: [String]?
    let borderTopStyle: String?
    let borderRightStyle: String?
    let borderBottomStyle: String?
    let borderLeftStyle: String?
    let boxShadow: [TXShadowLayer]?
}

struct TXGeneratedColumnProperties {
    let padding: CGFloat
    let gap: CGFloat
    let overflow: String
    let backgroundColor: String
    let borderRadius: [TXCornerRadius]?
    let borderTopLeftRadius: TXCornerRadius?
    let borderTopRightRadius: TXCornerRadius?
    let borderBottomRightRadius: TXCornerRadius?
    let borderBottomLeftRadius: TXCornerRadius?
    let borderWidth: [CGFloat]?
    let borderTopWidth: CGFloat?
    let borderRightWidth: CGFloat?
    let borderBottomWidth: CGFloat?
    let borderLeftWidth: CGFloat?
    let borderColor: [String]?
    let borderTopColor: String?
    let borderRightColor: String?
    let borderBottomColor: String?
    let borderLeftColor: String?
    let borderStyle: [String]?
    let borderTopStyle: String?
    let borderRightStyle: String?
    let borderBottomStyle: String?
    let borderLeftStyle: String?
    let boxShadow: [TXShadowLayer]?
}

struct TXGeneratedTextProperties {
    let padding: CGFloat
    let gap: CGFloat
    let overflow: String
    let backgroundColor: String
    let borderRadius: [TXCornerRadius]?
    let borderTopLeftRadius: TXCornerRadius?
    let borderTopRightRadius: TXCornerRadius?
    let borderBottomRightRadius: TXCornerRadius?
    let borderBottomLeftRadius: TXCornerRadius?
    let borderWidth: [CGFloat]?
    let borderTopWidth: CGFloat?
    let borderRightWidth: CGFloat?
    let borderBottomWidth: CGFloat?
    let borderLeftWidth: CGFloat?
    let borderColor: [String]?
    let borderTopColor: String?
    let borderRightColor: String?
    let borderBottomColor: String?
    let borderLeftColor: String?
    let borderStyle: [String]?
    let borderTopStyle: String?
    let borderRightStyle: String?
    let borderBottomStyle: String?
    let borderLeftStyle: String?
    let boxShadow: [TXShadowLayer]?
    let text: String
    let fontSize: CGFloat
    let fontWeight: Int
    let maxLines: Int
    let textAlign: String
    let lineHeight: CGFloat
    let letterSpacing: CGFloat
    let color: String
}

struct TXGeneratedButtonProperties {
    let padding: CGFloat
    let gap: CGFloat
    let overflow: String
    let backgroundColor: String
    let borderRadius: [TXCornerRadius]?
    let borderTopLeftRadius: TXCornerRadius?
    let borderTopRightRadius: TXCornerRadius?
    let borderBottomRightRadius: TXCornerRadius?
    let borderBottomLeftRadius: TXCornerRadius?
    let borderWidth: [CGFloat]?
    let borderTopWidth: CGFloat?
    let borderRightWidth: CGFloat?
    let borderBottomWidth: CGFloat?
    let borderLeftWidth: CGFloat?
    let borderColor: [String]?
    let borderTopColor: String?
    let borderRightColor: String?
    let borderBottomColor: String?
    let borderLeftColor: String?
    let borderStyle: [String]?
    let borderTopStyle: String?
    let borderRightStyle: String?
    let borderBottomStyle: String?
    let borderLeftStyle: String?
    let boxShadow: [TXShadowLayer]?
    let text: String
    let fontSize: CGFloat
    let fontWeight: Int
    let maxLines: Int
    let disabled: Bool
}

struct TXGeneratedImageProperties {
    let padding: CGFloat
    let gap: CGFloat
    let overflow: String
    let backgroundColor: String
    let borderRadius: [TXCornerRadius]?
    let borderTopLeftRadius: TXCornerRadius?
    let borderTopRightRadius: TXCornerRadius?
    let borderBottomRightRadius: TXCornerRadius?
    let borderBottomLeftRadius: TXCornerRadius?
    let borderWidth: [CGFloat]?
    let borderTopWidth: CGFloat?
    let borderRightWidth: CGFloat?
    let borderBottomWidth: CGFloat?
    let borderLeftWidth: CGFloat?
    let borderColor: [String]?
    let borderTopColor: String?
    let borderRightColor: String?
    let borderBottomColor: String?
    let borderLeftColor: String?
    let borderStyle: [String]?
    let borderTopStyle: String?
    let borderRightStyle: String?
    let borderBottomStyle: String?
    let borderLeftStyle: String?
    let boxShadow: [TXShadowLayer]?
    let url: String
    let placeholder: String
    let description: String
    let fit: String
    let loadAction: String
    let errorAction: String
}

struct TXGeneratedCardProperties {
    let padding: CGFloat
    let gap: CGFloat
    let overflow: String
    let backgroundColor: String
    let borderRadius: [TXCornerRadius]?
    let borderTopLeftRadius: TXCornerRadius?
    let borderTopRightRadius: TXCornerRadius?
    let borderBottomRightRadius: TXCornerRadius?
    let borderBottomLeftRadius: TXCornerRadius?
    let borderWidth: [CGFloat]?
    let borderTopWidth: CGFloat?
    let borderRightWidth: CGFloat?
    let borderBottomWidth: CGFloat?
    let borderLeftWidth: CGFloat?
    let borderColor: [String]?
    let borderTopColor: String?
    let borderRightColor: String?
    let borderBottomColor: String?
    let borderLeftColor: String?
    let borderStyle: [String]?
    let borderTopStyle: String?
    let borderRightStyle: String?
    let borderBottomStyle: String?
    let borderLeftStyle: String?
    let boxShadow: [TXShadowLayer]?
}

struct TXGeneratedListProperties {
    let padding: CGFloat
    let gap: CGFloat
    let overflow: String
    let backgroundColor: String
    let borderRadius: [TXCornerRadius]?
    let borderTopLeftRadius: TXCornerRadius?
    let borderTopRightRadius: TXCornerRadius?
    let borderBottomRightRadius: TXCornerRadius?
    let borderBottomLeftRadius: TXCornerRadius?
    let borderWidth: [CGFloat]?
    let borderTopWidth: CGFloat?
    let borderRightWidth: CGFloat?
    let borderBottomWidth: CGFloat?
    let borderLeftWidth: CGFloat?
    let borderColor: [String]?
    let borderTopColor: String?
    let borderRightColor: String?
    let borderBottomColor: String?
    let borderLeftColor: String?
    let borderStyle: [String]?
    let borderTopStyle: String?
    let borderRightStyle: String?
    let borderBottomStyle: String?
    let borderLeftStyle: String?
    let boxShadow: [TXShadowLayer]?
    let orientation: String
}

struct TXGeneratedScrollProperties {
    let padding: CGFloat
    let gap: CGFloat
    let overflow: String
    let backgroundColor: String
    let borderRadius: [TXCornerRadius]?
    let borderTopLeftRadius: TXCornerRadius?
    let borderTopRightRadius: TXCornerRadius?
    let borderBottomRightRadius: TXCornerRadius?
    let borderBottomLeftRadius: TXCornerRadius?
    let borderWidth: [CGFloat]?
    let borderTopWidth: CGFloat?
    let borderRightWidth: CGFloat?
    let borderBottomWidth: CGFloat?
    let borderLeftWidth: CGFloat?
    let borderColor: [String]?
    let borderTopColor: String?
    let borderRightColor: String?
    let borderBottomColor: String?
    let borderLeftColor: String?
    let borderStyle: [String]?
    let borderTopStyle: String?
    let borderRightStyle: String?
    let borderBottomStyle: String?
    let borderLeftStyle: String?
    let boxShadow: [TXShadowLayer]?
    let orientation: String
}

struct TXGeneratedCatalogBadgeProperties {
    let padding: CGFloat
    let gap: CGFloat
    let overflow: String
    let backgroundColor: String
    let borderRadius: [TXCornerRadius]?
    let borderTopLeftRadius: TXCornerRadius?
    let borderTopRightRadius: TXCornerRadius?
    let borderBottomRightRadius: TXCornerRadius?
    let borderBottomLeftRadius: TXCornerRadius?
    let borderWidth: [CGFloat]?
    let borderTopWidth: CGFloat?
    let borderRightWidth: CGFloat?
    let borderBottomWidth: CGFloat?
    let borderLeftWidth: CGFloat?
    let borderColor: [String]?
    let borderTopColor: String?
    let borderRightColor: String?
    let borderBottomColor: String?
    let borderLeftColor: String?
    let borderStyle: [String]?
    let borderTopStyle: String?
    let borderRightStyle: String?
    let borderBottomStyle: String?
    let borderLeftStyle: String?
    let boxShadow: [TXShadowLayer]?
    let label: String
}

struct TXGeneratedCatalogContainerProperties {
    let padding: CGFloat
    let gap: CGFloat
    let overflow: String
    let backgroundColor: String
    let borderRadius: [TXCornerRadius]?
    let borderTopLeftRadius: TXCornerRadius?
    let borderTopRightRadius: TXCornerRadius?
    let borderBottomRightRadius: TXCornerRadius?
    let borderBottomLeftRadius: TXCornerRadius?
    let borderWidth: [CGFloat]?
    let borderTopWidth: CGFloat?
    let borderRightWidth: CGFloat?
    let borderBottomWidth: CGFloat?
    let borderLeftWidth: CGFloat?
    let borderColor: [String]?
    let borderTopColor: String?
    let borderRightColor: String?
    let borderBottomColor: String?
    let borderLeftColor: String?
    let borderStyle: [String]?
    let borderTopStyle: String?
    let borderRightStyle: String?
    let borderBottomStyle: String?
    let borderLeftStyle: String?
    let boxShadow: [TXShadowLayer]?
}

struct TXGeneratedNodeProperties {
    private(set) var padding: CGFloat = 0
    private(set) var gap: CGFloat = 0
    private(set) var overflow: String = "hidden"
    private(set) var backgroundColor: String = ""
    private(set) var borderRadius: [TXCornerRadius]? = nil
    private(set) var borderTopLeftRadius: TXCornerRadius? = nil
    private(set) var borderTopRightRadius: TXCornerRadius? = nil
    private(set) var borderBottomRightRadius: TXCornerRadius? = nil
    private(set) var borderBottomLeftRadius: TXCornerRadius? = nil
    private(set) var borderWidth: [CGFloat]? = nil
    private(set) var borderTopWidth: CGFloat? = nil
    private(set) var borderRightWidth: CGFloat? = nil
    private(set) var borderBottomWidth: CGFloat? = nil
    private(set) var borderLeftWidth: CGFloat? = nil
    private(set) var borderColor: [String]? = nil
    private(set) var borderTopColor: String? = nil
    private(set) var borderRightColor: String? = nil
    private(set) var borderBottomColor: String? = nil
    private(set) var borderLeftColor: String? = nil
    private(set) var borderStyle: [String]? = nil
    private(set) var borderTopStyle: String? = nil
    private(set) var borderRightStyle: String? = nil
    private(set) var borderBottomStyle: String? = nil
    private(set) var borderLeftStyle: String? = nil
    private(set) var boxShadow: [TXShadowLayer]? = nil
    private(set) var text: String = ""
    private(set) var fontSize: CGFloat = 15
    private(set) var fontWeight: Int = 400
    private(set) var maxLines: Int = 0
    private(set) var textAlign: String = "left"
    private(set) var lineHeight: CGFloat = 0
    private(set) var letterSpacing: CGFloat = 0
    private(set) var color: String = ""
    private(set) var disabled: Bool = false
    private(set) var url: String = ""
    private(set) var placeholder: String = ""
    private(set) var description: String = ""
    private(set) var fit: String = "fill"
    private(set) var loadAction: String = ""
    private(set) var errorAction: String = ""
    private(set) var orientation: String = "vertical"
    private(set) var label: String = ""

    var viewProperties: TXGeneratedViewProperties {
        TXGeneratedViewProperties(
            padding: padding,
            gap: gap,
            overflow: overflow,
            backgroundColor: backgroundColor,
            borderRadius: borderRadius,
            borderTopLeftRadius: borderTopLeftRadius,
            borderTopRightRadius: borderTopRightRadius,
            borderBottomRightRadius: borderBottomRightRadius,
            borderBottomLeftRadius: borderBottomLeftRadius,
            borderWidth: borderWidth,
            borderTopWidth: borderTopWidth,
            borderRightWidth: borderRightWidth,
            borderBottomWidth: borderBottomWidth,
            borderLeftWidth: borderLeftWidth,
            borderColor: borderColor,
            borderTopColor: borderTopColor,
            borderRightColor: borderRightColor,
            borderBottomColor: borderBottomColor,
            borderLeftColor: borderLeftColor,
            borderStyle: borderStyle,
            borderTopStyle: borderTopStyle,
            borderRightStyle: borderRightStyle,
            borderBottomStyle: borderBottomStyle,
            borderLeftStyle: borderLeftStyle,
            boxShadow: boxShadow
        )
    }

    var rowProperties: TXGeneratedRowProperties {
        TXGeneratedRowProperties(
            padding: padding,
            gap: gap,
            overflow: overflow,
            backgroundColor: backgroundColor,
            borderRadius: borderRadius,
            borderTopLeftRadius: borderTopLeftRadius,
            borderTopRightRadius: borderTopRightRadius,
            borderBottomRightRadius: borderBottomRightRadius,
            borderBottomLeftRadius: borderBottomLeftRadius,
            borderWidth: borderWidth,
            borderTopWidth: borderTopWidth,
            borderRightWidth: borderRightWidth,
            borderBottomWidth: borderBottomWidth,
            borderLeftWidth: borderLeftWidth,
            borderColor: borderColor,
            borderTopColor: borderTopColor,
            borderRightColor: borderRightColor,
            borderBottomColor: borderBottomColor,
            borderLeftColor: borderLeftColor,
            borderStyle: borderStyle,
            borderTopStyle: borderTopStyle,
            borderRightStyle: borderRightStyle,
            borderBottomStyle: borderBottomStyle,
            borderLeftStyle: borderLeftStyle,
            boxShadow: boxShadow
        )
    }

    var columnProperties: TXGeneratedColumnProperties {
        TXGeneratedColumnProperties(
            padding: padding,
            gap: gap,
            overflow: overflow,
            backgroundColor: backgroundColor,
            borderRadius: borderRadius,
            borderTopLeftRadius: borderTopLeftRadius,
            borderTopRightRadius: borderTopRightRadius,
            borderBottomRightRadius: borderBottomRightRadius,
            borderBottomLeftRadius: borderBottomLeftRadius,
            borderWidth: borderWidth,
            borderTopWidth: borderTopWidth,
            borderRightWidth: borderRightWidth,
            borderBottomWidth: borderBottomWidth,
            borderLeftWidth: borderLeftWidth,
            borderColor: borderColor,
            borderTopColor: borderTopColor,
            borderRightColor: borderRightColor,
            borderBottomColor: borderBottomColor,
            borderLeftColor: borderLeftColor,
            borderStyle: borderStyle,
            borderTopStyle: borderTopStyle,
            borderRightStyle: borderRightStyle,
            borderBottomStyle: borderBottomStyle,
            borderLeftStyle: borderLeftStyle,
            boxShadow: boxShadow
        )
    }

    var textProperties: TXGeneratedTextProperties {
        TXGeneratedTextProperties(
            padding: padding,
            gap: gap,
            overflow: overflow,
            backgroundColor: backgroundColor,
            borderRadius: borderRadius,
            borderTopLeftRadius: borderTopLeftRadius,
            borderTopRightRadius: borderTopRightRadius,
            borderBottomRightRadius: borderBottomRightRadius,
            borderBottomLeftRadius: borderBottomLeftRadius,
            borderWidth: borderWidth,
            borderTopWidth: borderTopWidth,
            borderRightWidth: borderRightWidth,
            borderBottomWidth: borderBottomWidth,
            borderLeftWidth: borderLeftWidth,
            borderColor: borderColor,
            borderTopColor: borderTopColor,
            borderRightColor: borderRightColor,
            borderBottomColor: borderBottomColor,
            borderLeftColor: borderLeftColor,
            borderStyle: borderStyle,
            borderTopStyle: borderTopStyle,
            borderRightStyle: borderRightStyle,
            borderBottomStyle: borderBottomStyle,
            borderLeftStyle: borderLeftStyle,
            boxShadow: boxShadow,
            text: text,
            fontSize: fontSize,
            fontWeight: fontWeight,
            maxLines: maxLines,
            textAlign: textAlign,
            lineHeight: lineHeight,
            letterSpacing: letterSpacing,
            color: color
        )
    }

    var buttonProperties: TXGeneratedButtonProperties {
        TXGeneratedButtonProperties(
            padding: padding,
            gap: gap,
            overflow: overflow,
            backgroundColor: backgroundColor,
            borderRadius: borderRadius,
            borderTopLeftRadius: borderTopLeftRadius,
            borderTopRightRadius: borderTopRightRadius,
            borderBottomRightRadius: borderBottomRightRadius,
            borderBottomLeftRadius: borderBottomLeftRadius,
            borderWidth: borderWidth,
            borderTopWidth: borderTopWidth,
            borderRightWidth: borderRightWidth,
            borderBottomWidth: borderBottomWidth,
            borderLeftWidth: borderLeftWidth,
            borderColor: borderColor,
            borderTopColor: borderTopColor,
            borderRightColor: borderRightColor,
            borderBottomColor: borderBottomColor,
            borderLeftColor: borderLeftColor,
            borderStyle: borderStyle,
            borderTopStyle: borderTopStyle,
            borderRightStyle: borderRightStyle,
            borderBottomStyle: borderBottomStyle,
            borderLeftStyle: borderLeftStyle,
            boxShadow: boxShadow,
            text: text,
            fontSize: fontSize,
            fontWeight: fontWeight,
            maxLines: maxLines,
            disabled: disabled
        )
    }

    var imageProperties: TXGeneratedImageProperties {
        TXGeneratedImageProperties(
            padding: padding,
            gap: gap,
            overflow: overflow,
            backgroundColor: backgroundColor,
            borderRadius: borderRadius,
            borderTopLeftRadius: borderTopLeftRadius,
            borderTopRightRadius: borderTopRightRadius,
            borderBottomRightRadius: borderBottomRightRadius,
            borderBottomLeftRadius: borderBottomLeftRadius,
            borderWidth: borderWidth,
            borderTopWidth: borderTopWidth,
            borderRightWidth: borderRightWidth,
            borderBottomWidth: borderBottomWidth,
            borderLeftWidth: borderLeftWidth,
            borderColor: borderColor,
            borderTopColor: borderTopColor,
            borderRightColor: borderRightColor,
            borderBottomColor: borderBottomColor,
            borderLeftColor: borderLeftColor,
            borderStyle: borderStyle,
            borderTopStyle: borderTopStyle,
            borderRightStyle: borderRightStyle,
            borderBottomStyle: borderBottomStyle,
            borderLeftStyle: borderLeftStyle,
            boxShadow: boxShadow,
            url: url,
            placeholder: placeholder,
            description: description,
            fit: fit,
            loadAction: loadAction,
            errorAction: errorAction
        )
    }

    var cardProperties: TXGeneratedCardProperties {
        TXGeneratedCardProperties(
            padding: padding,
            gap: gap,
            overflow: overflow,
            backgroundColor: backgroundColor,
            borderRadius: borderRadius,
            borderTopLeftRadius: borderTopLeftRadius,
            borderTopRightRadius: borderTopRightRadius,
            borderBottomRightRadius: borderBottomRightRadius,
            borderBottomLeftRadius: borderBottomLeftRadius,
            borderWidth: borderWidth,
            borderTopWidth: borderTopWidth,
            borderRightWidth: borderRightWidth,
            borderBottomWidth: borderBottomWidth,
            borderLeftWidth: borderLeftWidth,
            borderColor: borderColor,
            borderTopColor: borderTopColor,
            borderRightColor: borderRightColor,
            borderBottomColor: borderBottomColor,
            borderLeftColor: borderLeftColor,
            borderStyle: borderStyle,
            borderTopStyle: borderTopStyle,
            borderRightStyle: borderRightStyle,
            borderBottomStyle: borderBottomStyle,
            borderLeftStyle: borderLeftStyle,
            boxShadow: boxShadow
        )
    }

    var listProperties: TXGeneratedListProperties {
        TXGeneratedListProperties(
            padding: padding,
            gap: gap,
            overflow: overflow,
            backgroundColor: backgroundColor,
            borderRadius: borderRadius,
            borderTopLeftRadius: borderTopLeftRadius,
            borderTopRightRadius: borderTopRightRadius,
            borderBottomRightRadius: borderBottomRightRadius,
            borderBottomLeftRadius: borderBottomLeftRadius,
            borderWidth: borderWidth,
            borderTopWidth: borderTopWidth,
            borderRightWidth: borderRightWidth,
            borderBottomWidth: borderBottomWidth,
            borderLeftWidth: borderLeftWidth,
            borderColor: borderColor,
            borderTopColor: borderTopColor,
            borderRightColor: borderRightColor,
            borderBottomColor: borderBottomColor,
            borderLeftColor: borderLeftColor,
            borderStyle: borderStyle,
            borderTopStyle: borderTopStyle,
            borderRightStyle: borderRightStyle,
            borderBottomStyle: borderBottomStyle,
            borderLeftStyle: borderLeftStyle,
            boxShadow: boxShadow,
            orientation: orientation
        )
    }

    var scrollProperties: TXGeneratedScrollProperties {
        TXGeneratedScrollProperties(
            padding: padding,
            gap: gap,
            overflow: overflow,
            backgroundColor: backgroundColor,
            borderRadius: borderRadius,
            borderTopLeftRadius: borderTopLeftRadius,
            borderTopRightRadius: borderTopRightRadius,
            borderBottomRightRadius: borderBottomRightRadius,
            borderBottomLeftRadius: borderBottomLeftRadius,
            borderWidth: borderWidth,
            borderTopWidth: borderTopWidth,
            borderRightWidth: borderRightWidth,
            borderBottomWidth: borderBottomWidth,
            borderLeftWidth: borderLeftWidth,
            borderColor: borderColor,
            borderTopColor: borderTopColor,
            borderRightColor: borderRightColor,
            borderBottomColor: borderBottomColor,
            borderLeftColor: borderLeftColor,
            borderStyle: borderStyle,
            borderTopStyle: borderTopStyle,
            borderRightStyle: borderRightStyle,
            borderBottomStyle: borderBottomStyle,
            borderLeftStyle: borderLeftStyle,
            boxShadow: boxShadow,
            orientation: orientation
        )
    }

    var catalogBadgeProperties: TXGeneratedCatalogBadgeProperties {
        TXGeneratedCatalogBadgeProperties(
            padding: padding,
            gap: gap,
            overflow: overflow,
            backgroundColor: backgroundColor,
            borderRadius: borderRadius,
            borderTopLeftRadius: borderTopLeftRadius,
            borderTopRightRadius: borderTopRightRadius,
            borderBottomRightRadius: borderBottomRightRadius,
            borderBottomLeftRadius: borderBottomLeftRadius,
            borderWidth: borderWidth,
            borderTopWidth: borderTopWidth,
            borderRightWidth: borderRightWidth,
            borderBottomWidth: borderBottomWidth,
            borderLeftWidth: borderLeftWidth,
            borderColor: borderColor,
            borderTopColor: borderTopColor,
            borderRightColor: borderRightColor,
            borderBottomColor: borderBottomColor,
            borderLeftColor: borderLeftColor,
            borderStyle: borderStyle,
            borderTopStyle: borderTopStyle,
            borderRightStyle: borderRightStyle,
            borderBottomStyle: borderBottomStyle,
            borderLeftStyle: borderLeftStyle,
            boxShadow: boxShadow,
            label: label
        )
    }

    var catalogContainerProperties: TXGeneratedCatalogContainerProperties {
        TXGeneratedCatalogContainerProperties(
            padding: padding,
            gap: gap,
            overflow: overflow,
            backgroundColor: backgroundColor,
            borderRadius: borderRadius,
            borderTopLeftRadius: borderTopLeftRadius,
            borderTopRightRadius: borderTopRightRadius,
            borderBottomRightRadius: borderBottomRightRadius,
            borderBottomLeftRadius: borderBottomLeftRadius,
            borderWidth: borderWidth,
            borderTopWidth: borderTopWidth,
            borderRightWidth: borderRightWidth,
            borderBottomWidth: borderBottomWidth,
            borderLeftWidth: borderLeftWidth,
            borderColor: borderColor,
            borderTopColor: borderTopColor,
            borderRightColor: borderRightColor,
            borderBottomColor: borderBottomColor,
            borderLeftColor: borderLeftColor,
            borderStyle: borderStyle,
            borderTopStyle: borderTopStyle,
            borderRightStyle: borderRightStyle,
            borderBottomStyle: borderBottomStyle,
            borderLeftStyle: borderLeftStyle,
            boxShadow: boxShadow
        )
    }

    mutating func apply(_ component: String, domain: TXRenderOperation.Domain, name: String, value: TXJSONValue?)
        -> TXGeneratedUpdate?
    {
        switch (domain, name) {
        case (.style, "padding"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            if case .number(let typed)? = value { padding = CGFloat(typed) } else { padding = 0 }
            return TXGeneratedUpdate.component
        case (.style, "gap"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            if case .number(let typed)? = value { gap = CGFloat(typed) } else { gap = 0 }
            return TXGeneratedUpdate.component
        case (.style, "overflow"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            if case .string(let typed)? = value { overflow = typed } else { overflow = "hidden" }
            return TXGeneratedUpdate.appearance
        case (.style, "backgroundColor"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            if case .string(let typed)? = value { backgroundColor = typed } else { backgroundColor = "" }
            return TXGeneratedUpdate.appearance
        case (.style, "borderRadius"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderRadius = txParseCornerRadii(value)
            return TXGeneratedUpdate.appearance
        case (.style, "borderTopLeftRadius"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderTopLeftRadius = txParseCornerRadius(value)
            return TXGeneratedUpdate.appearance
        case (.style, "borderTopRightRadius"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderTopRightRadius = txParseCornerRadius(value)
            return TXGeneratedUpdate.appearance
        case (.style, "borderBottomRightRadius"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderBottomRightRadius = txParseCornerRadius(value)
            return TXGeneratedUpdate.appearance
        case (.style, "borderBottomLeftRadius"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderBottomLeftRadius = txParseCornerRadius(value)
            return TXGeneratedUpdate.appearance
        case (.style, "borderWidth"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderWidth = txParseEdgeNumbers(value)
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderTopWidth"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderTopWidth = txParseOptionalNumber(value)
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderRightWidth"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderRightWidth = txParseOptionalNumber(value)
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderBottomWidth"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderBottomWidth = txParseOptionalNumber(value)
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderLeftWidth"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderLeftWidth = txParseOptionalNumber(value)
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderColor"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderColor = txParseEdgeStrings(value)
            return TXGeneratedUpdate.appearance
        case (.style, "borderTopColor"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderTopColor = txParseOptionalString(value)
            return TXGeneratedUpdate.appearance
        case (.style, "borderRightColor"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderRightColor = txParseOptionalString(value)
            return TXGeneratedUpdate.appearance
        case (.style, "borderBottomColor"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderBottomColor = txParseOptionalString(value)
            return TXGeneratedUpdate.appearance
        case (.style, "borderLeftColor"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderLeftColor = txParseOptionalString(value)
            return TXGeneratedUpdate.appearance
        case (.style, "borderStyle"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderStyle = txParseEdgeStrings(value)
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderTopStyle"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderTopStyle = txParseOptionalString(value)
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderRightStyle"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderRightStyle = txParseOptionalString(value)
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderBottomStyle"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderBottomStyle = txParseOptionalString(value)
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderLeftStyle"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            borderLeftStyle = txParseOptionalString(value)
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "boxShadow"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer",
                ].contains(component)
            else {
                return nil
            }
            boxShadow = txParseShadowLayers(value)
            return TXGeneratedUpdate.appearance
        case (.props, "text"):
            guard ["Text", "Button"].contains(component) else { return nil }
            if case .string(let typed)? = value { text = typed } else { text = "" }
            return TXGeneratedUpdate.component
        case (.style, "fontSize"):
            guard ["Text", "Button"].contains(component) else { return nil }
            if case .number(let typed)? = value { fontSize = CGFloat(typed) } else { fontSize = 15 }
            return TXGeneratedUpdate.component
        case (.style, "fontWeight"):
            guard ["Text", "Button"].contains(component) else { return nil }
            if case .number(let typed)? = value { fontWeight = Int(typed) } else { fontWeight = 400 }
            return TXGeneratedUpdate.component
        case (.style, "maxLines"):
            guard ["Text", "Button"].contains(component) else { return nil }
            if case .number(let typed)? = value { maxLines = Int(typed) } else { maxLines = 0 }
            return TXGeneratedUpdate.component
        case (.style, "textAlign"):
            guard ["Text"].contains(component) else { return nil }
            if case .string(let typed)? = value { textAlign = typed } else { textAlign = "left" }
            return TXGeneratedUpdate.component
        case (.style, "lineHeight"):
            guard ["Text"].contains(component) else { return nil }
            if case .number(let typed)? = value { lineHeight = CGFloat(typed) } else { lineHeight = 0 }
            return TXGeneratedUpdate.component
        case (.style, "letterSpacing"):
            guard ["Text"].contains(component) else { return nil }
            if case .number(let typed)? = value { letterSpacing = CGFloat(typed) } else { letterSpacing = 0 }
            return TXGeneratedUpdate.component
        case (.style, "color"):
            guard ["Text"].contains(component) else { return nil }
            if case .string(let typed)? = value { color = typed } else { color = "" }
            return TXGeneratedUpdate.component
        case (.props, "disabled"):
            guard ["Button"].contains(component) else { return nil }
            if case .boolean(let typed)? = value { disabled = typed } else { disabled = false }
            return TXGeneratedUpdate.interaction
        case (.props, "url"):
            guard ["Image"].contains(component) else { return nil }
            if case .string(let typed)? = value { url = typed } else { url = "" }
            return TXGeneratedUpdate.component
        case (.props, "placeholder"):
            guard ["Image"].contains(component) else { return nil }
            if case .string(let typed)? = value { placeholder = typed } else { placeholder = "" }
            return TXGeneratedUpdate.component
        case (.props, "description"):
            guard ["Image"].contains(component) else { return nil }
            if case .string(let typed)? = value { description = typed } else { description = "" }
            return TXGeneratedUpdate.component
        case (.props, "fit"):
            guard ["Image"].contains(component) else { return nil }
            if case .string(let typed)? = value { fit = typed } else { fit = "fill" }
            return TXGeneratedUpdate.component
        case (.props, "loadAction"):
            guard ["Image"].contains(component) else { return nil }
            if case .string(let typed)? = value { loadAction = typed } else { loadAction = "" }
            return TXGeneratedUpdate.none
        case (.props, "errorAction"):
            guard ["Image"].contains(component) else { return nil }
            if case .string(let typed)? = value { errorAction = typed } else { errorAction = "" }
            return TXGeneratedUpdate.none
        case (.props, "orientation"):
            guard ["List", "Scroll"].contains(component) else { return nil }
            if case .string(let typed)? = value { orientation = typed } else { orientation = "vertical" }
            return TXGeneratedUpdate.component
        case (.props, "label"):
            guard ["CatalogBadge"].contains(component) else { return nil }
            if case .string(let typed)? = value { label = typed } else { label = "" }
            return TXGeneratedUpdate.component
        default: return nil
        }
    }
}

enum TXGeneratedCatalogManifest {
    static func value(for name: String) -> String? {
        switch name {
        case "CatalogBadge": return "{\"name\":\"CatalogBadge\",\"props\":{\"label\":\"string\"},\"children\":false}"
        case "CatalogContainer": return "{\"name\":\"CatalogContainer\",\"props\":{},\"children\":true}"
        default: return nil
        }
    }
}

public struct TXCatalogBadgeProps {
    public let label: String

    init(_ source: TXGeneratedNodeProperties) {
        label = source.label
    }
}

public struct TXCatalogContainerProps {

    init(_ source: TXGeneratedNodeProperties) {
    }
}

public enum TXCatalogProps {
    case catalogBadge(TXCatalogBadgeProps)
    case catalogContainer(TXCatalogContainerProps)
}

func txCatalogProps(_ name: String, _ source: TXGeneratedNodeProperties) -> TXCatalogProps? {
    switch name {
    case "CatalogBadge": return .catalogBadge(TXCatalogBadgeProps(source))
    case "CatalogContainer": return .catalogContainer(TXCatalogContainerProps(source))
    default: return nil
    }
}
