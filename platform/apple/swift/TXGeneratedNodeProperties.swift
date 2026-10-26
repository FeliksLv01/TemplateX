import CoreGraphics

enum TXGeneratedUpdate {
    case none, component, appearance, interaction, componentAndAppearance
}

struct TXGeneratedNodeProperties {
    private(set) var padding: CGFloat = 0
    private(set) var gap: CGFloat = 0
    private(set) var position: String = "relative"
    private(set) var top: CGFloat? = nil
    private(set) var right: CGFloat? = nil
    private(set) var bottom: CGFloat? = nil
    private(set) var left: CGFloat? = nil
    private(set) var display: String = "flex"
    private(set) var opacity: CGFloat = 1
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
    private(set) var scrollBarEnable: Bool = true
    private(set) var orientation: String = "vertical"
    private(set) var label: String = ""
    private(set) var checked: Bool = false
    private(set) var indeterminate: Bool = false
    private(set) var shape: String = "circle"
    private(set) var changeAction: String = ""
    private(set) var checkedColor: String = "#3077F1"
    private(set) var uncheckedBorderColor: String = "#CCCCCC"
    private(set) var checkmarkColor: String = "#FFFFFF"
    private(set) var disabledFillColor: String = "#F2F2F2"
    private(set) var value: String = ""
    private(set) var readOnly: Bool = false
    private(set) var inputAction: String = ""

    var viewProperties: TXGeneratedViewProperties {
        TXGeneratedViewProperties(
            padding: padding,
            gap: gap,
            overflow: overflow,
            position: position,
            top: top,
            right: right,
            bottom: bottom,
            left: left,
            opacity: opacity,
            display: display,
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
            position: position,
            top: top,
            right: right,
            bottom: bottom,
            left: left,
            opacity: opacity,
            display: display,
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
            position: position,
            top: top,
            right: right,
            bottom: bottom,
            left: left,
            opacity: opacity,
            display: display,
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
            text: text,
            fontSize: fontSize,
            fontWeight: fontWeight,
            maxLines: maxLines,
            textAlign: textAlign,
            lineHeight: lineHeight,
            letterSpacing: letterSpacing,
            color: color,
            padding: padding,
            gap: gap,
            overflow: overflow,
            position: position,
            top: top,
            right: right,
            bottom: bottom,
            left: left,
            opacity: opacity,
            display: display,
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

    var buttonProperties: TXGeneratedButtonProperties {
        TXGeneratedButtonProperties(
            text: text,
            disabled: disabled,
            fontSize: fontSize,
            fontWeight: fontWeight,
            maxLines: maxLines,
            color: color,
            padding: padding,
            gap: gap,
            overflow: overflow,
            position: position,
            top: top,
            right: right,
            bottom: bottom,
            left: left,
            opacity: opacity,
            display: display,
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

    var imageProperties: TXGeneratedImageProperties {
        TXGeneratedImageProperties(
            url: url,
            placeholder: placeholder,
            description: description,
            fit: fit,
            loadAction: loadAction,
            errorAction: errorAction,
            padding: padding,
            gap: gap,
            overflow: overflow,
            position: position,
            top: top,
            right: right,
            bottom: bottom,
            left: left,
            opacity: opacity,
            display: display,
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

    var cardProperties: TXGeneratedCardProperties {
        TXGeneratedCardProperties(
            padding: padding,
            gap: gap,
            overflow: overflow,
            position: position,
            top: top,
            right: right,
            bottom: bottom,
            left: left,
            opacity: opacity,
            display: display,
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
            orientation: orientation,
            scrollBarEnable: scrollBarEnable,
            padding: padding,
            gap: gap,
            overflow: overflow,
            position: position,
            top: top,
            right: right,
            bottom: bottom,
            left: left,
            opacity: opacity,
            display: display,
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

    var scrollProperties: TXGeneratedScrollProperties {
        TXGeneratedScrollProperties(
            orientation: orientation,
            scrollBarEnable: scrollBarEnable,
            padding: padding,
            gap: gap,
            overflow: overflow,
            position: position,
            top: top,
            right: right,
            bottom: bottom,
            left: left,
            opacity: opacity,
            display: display,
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

    var catalogBadgeProperties: TXGeneratedCatalogBadgeProperties {
        TXGeneratedCatalogBadgeProperties(
            label: label,
            padding: padding,
            gap: gap,
            overflow: overflow,
            position: position,
            top: top,
            right: right,
            bottom: bottom,
            left: left,
            opacity: opacity,
            display: display,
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

    var catalogContainerProperties: TXGeneratedCatalogContainerProperties {
        TXGeneratedCatalogContainerProperties(
            padding: padding,
            gap: gap,
            overflow: overflow,
            position: position,
            top: top,
            right: right,
            bottom: bottom,
            left: left,
            opacity: opacity,
            display: display,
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

    var checkBoxProperties: TXGeneratedCheckBoxProperties {
        TXGeneratedCheckBoxProperties(
            checked: checked,
            indeterminate: indeterminate,
            disabled: disabled,
            shape: shape,
            description: description,
            changeAction: changeAction,
            checkedColor: checkedColor,
            uncheckedBorderColor: uncheckedBorderColor,
            checkmarkColor: checkmarkColor,
            disabledFillColor: disabledFillColor,
            padding: padding,
            gap: gap,
            overflow: overflow,
            position: position,
            top: top,
            right: right,
            bottom: bottom,
            left: left,
            opacity: opacity,
            display: display,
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

    var textFieldProperties: TXGeneratedTextFieldProperties {
        TXGeneratedTextFieldProperties(
            value: value,
            placeholder: placeholder,
            disabled: disabled,
            readOnly: readOnly,
            inputAction: inputAction,
            fontSize: fontSize,
            fontWeight: fontWeight,
            color: color,
            textAlign: textAlign,
            letterSpacing: letterSpacing,
            padding: padding,
            gap: gap,
            overflow: overflow,
            position: position,
            top: top,
            right: right,
            bottom: bottom,
            left: left,
            opacity: opacity,
            display: display,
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
                ].contains(component)
            else {
                return nil
            }
            if case .number(let typed)? = value { gap = CGFloat(typed) } else { gap = 0 }
            return TXGeneratedUpdate.component
        case (.style, "position"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
                ].contains(component)
            else {
                return nil
            }
            if case .string(let typed)? = value { position = typed } else { position = "relative" }
            return TXGeneratedUpdate.none
        case (.style, "top"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
                ].contains(component)
            else {
                return nil
            }
            top = txParseOptionalNumber(value)
            return TXGeneratedUpdate.none
        case (.style, "right"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
                ].contains(component)
            else {
                return nil
            }
            right = txParseOptionalNumber(value)
            return TXGeneratedUpdate.none
        case (.style, "bottom"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
                ].contains(component)
            else {
                return nil
            }
            bottom = txParseOptionalNumber(value)
            return TXGeneratedUpdate.none
        case (.style, "left"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
                ].contains(component)
            else {
                return nil
            }
            left = txParseOptionalNumber(value)
            return TXGeneratedUpdate.none
        case (.style, "display"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
                ].contains(component)
            else {
                return nil
            }
            if case .string(let typed)? = value { display = typed } else { display = "flex" }
            return TXGeneratedUpdate.appearance
        case (.style, "opacity"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
                ].contains(component)
            else {
                return nil
            }
            if case .number(let typed)? = value { opacity = CGFloat(typed) } else { opacity = 1 }
            return TXGeneratedUpdate.appearance
        case (.style, "overflow"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "TextField",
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
            guard ["Text", "Button", "TextField"].contains(component) else { return nil }
            if case .number(let typed)? = value { fontSize = CGFloat(typed) } else { fontSize = 15 }
            return TXGeneratedUpdate.component
        case (.style, "fontWeight"):
            guard ["Text", "Button", "TextField"].contains(component) else { return nil }
            if case .number(let typed)? = value { fontWeight = Int(typed) } else { fontWeight = 400 }
            return TXGeneratedUpdate.component
        case (.style, "maxLines"):
            guard ["Text", "Button"].contains(component) else { return nil }
            if case .number(let typed)? = value { maxLines = Int(typed) } else { maxLines = 0 }
            return TXGeneratedUpdate.component
        case (.style, "textAlign"):
            guard ["Text", "TextField"].contains(component) else { return nil }
            if case .string(let typed)? = value { textAlign = typed } else { textAlign = "left" }
            return TXGeneratedUpdate.component
        case (.style, "lineHeight"):
            guard ["Text"].contains(component) else { return nil }
            if case .number(let typed)? = value { lineHeight = CGFloat(typed) } else { lineHeight = 0 }
            return TXGeneratedUpdate.component
        case (.style, "letterSpacing"):
            guard ["Text", "TextField"].contains(component) else { return nil }
            if case .number(let typed)? = value { letterSpacing = CGFloat(typed) } else { letterSpacing = 0 }
            return TXGeneratedUpdate.component
        case (.style, "color"):
            guard ["Text", "Button", "TextField"].contains(component) else { return nil }
            if case .string(let typed)? = value { color = typed } else { color = "" }
            return TXGeneratedUpdate.component
        case (.props, "disabled"):
            guard ["Button", "CheckBox", "TextField"].contains(component) else { return nil }
            if case .boolean(let typed)? = value { disabled = typed } else { disabled = false }
            return TXGeneratedUpdate.interaction
        case (.props, "url"):
            guard ["Image"].contains(component) else { return nil }
            if case .string(let typed)? = value { url = typed } else { url = "" }
            return TXGeneratedUpdate.component
        case (.props, "placeholder"):
            guard ["Image", "TextField"].contains(component) else { return nil }
            if case .string(let typed)? = value { placeholder = typed } else { placeholder = "" }
            return TXGeneratedUpdate.component
        case (.props, "description"):
            guard ["Image", "CheckBox"].contains(component) else { return nil }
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
        case (.props, "scrollBarEnable"):
            guard ["List", "Scroll"].contains(component) else { return nil }
            if case .boolean(let typed)? = value { scrollBarEnable = typed } else { scrollBarEnable = true }
            return TXGeneratedUpdate.component
        case (.props, "orientation"):
            guard ["List", "Scroll"].contains(component) else { return nil }
            if case .string(let typed)? = value { orientation = typed } else { orientation = "vertical" }
            return TXGeneratedUpdate.component
        case (.props, "label"):
            guard ["CatalogBadge"].contains(component) else { return nil }
            if case .string(let typed)? = value { label = typed } else { label = "" }
            return TXGeneratedUpdate.component
        case (.props, "checked"):
            guard ["CheckBox"].contains(component) else { return nil }
            if case .boolean(let typed)? = value { checked = typed } else { checked = false }
            return TXGeneratedUpdate.component
        case (.props, "indeterminate"):
            guard ["CheckBox"].contains(component) else { return nil }
            if case .boolean(let typed)? = value { indeterminate = typed } else { indeterminate = false }
            return TXGeneratedUpdate.component
        case (.props, "shape"):
            guard ["CheckBox"].contains(component) else { return nil }
            if case .string(let typed)? = value { shape = typed } else { shape = "circle" }
            return TXGeneratedUpdate.component
        case (.props, "changeAction"):
            guard ["CheckBox"].contains(component) else { return nil }
            if case .string(let typed)? = value { changeAction = typed } else { changeAction = "" }
            return TXGeneratedUpdate.component
        case (.style, "checkedColor"):
            guard ["CheckBox"].contains(component) else { return nil }
            if case .string(let typed)? = value { checkedColor = typed } else { checkedColor = "#3077F1" }
            return TXGeneratedUpdate.component
        case (.style, "uncheckedBorderColor"):
            guard ["CheckBox"].contains(component) else { return nil }
            if case .string(let typed)? = value {
                uncheckedBorderColor = typed
            } else {
                uncheckedBorderColor = "#CCCCCC"
            }
            return TXGeneratedUpdate.component
        case (.style, "checkmarkColor"):
            guard ["CheckBox"].contains(component) else { return nil }
            if case .string(let typed)? = value { checkmarkColor = typed } else { checkmarkColor = "#FFFFFF" }
            return TXGeneratedUpdate.component
        case (.style, "disabledFillColor"):
            guard ["CheckBox"].contains(component) else { return nil }
            if case .string(let typed)? = value { disabledFillColor = typed } else { disabledFillColor = "#F2F2F2" }
            return TXGeneratedUpdate.component
        case (.props, "value"):
            guard ["TextField"].contains(component) else { return nil }
            if case .string(let typed)? = value { self.value = typed } else { self.value = "" }
            return TXGeneratedUpdate.component
        case (.props, "readOnly"):
            guard ["TextField"].contains(component) else { return nil }
            if case .boolean(let typed)? = value { readOnly = typed } else { readOnly = false }
            return TXGeneratedUpdate.component
        case (.props, "inputAction"):
            guard ["TextField"].contains(component) else { return nil }
            if case .string(let typed)? = value { inputAction = typed } else { inputAction = "" }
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

extension TXCatalogBadgeProps {

    init(_ source: TXGeneratedNodeProperties) {
        label = source.label
    }
}

extension TXCatalogContainerProps {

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
