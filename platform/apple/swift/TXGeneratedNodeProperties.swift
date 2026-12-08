import CoreGraphics

enum TXGeneratedUpdate {
    case none, component, appearance, interaction, componentAndAppearance
}

private func txPropertySlot(_ component: String, _ domain: TXRenderOperation.Domain, _ name: String) -> String {
    switch (component, domain, name) {
    case ("Divider", .props, "color"): return "dividerColor"
    case ("Divider", .props, "orientation"): return "dividerOrientation"
    case ("Slider", .props, "value"): return "sliderValue"
    default: return name
    }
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
    private(set) var spanCount: Int = 1
    private(set) var label: String = ""
    private(set) var checked: Bool = false
    private(set) var indeterminate: Bool = false
    private(set) var shape: String = "circle"
    private(set) var changeAction: String = ""
    private(set) var checkedColor: String = "#3077F1"
    private(set) var uncheckedBorderColor: String = "#CCCCCC"
    private(set) var checkmarkColor: String = "#FFFFFF"
    private(set) var disabledFillColor: String = "#F2F2F2"
    private(set) var thickness: CGFloat = 1
    private(set) var dividerColor: String = "#E5E5E5"
    private(set) var axis: String = "horizontal"
    private(set) var dividerOrientation: String = "horizontal"
    private(set) var changeEndAction: String = ""
    private(set) var step: CGFloat? = nil
    private(set) var max: CGFloat = 100
    private(set) var min: CGFloat = 0
    private(set) var sliderValue: CGFloat = 0
    private(set) var inactiveTrackColor: String = ""
    private(set) var activeTrackColor: String = ""
    private(set) var thumbColor: String = ""
    private(set) var selectedIndex: Int = 0
    private(set) var titles: String = ""
    private(set) var tabBarHeight: CGFloat = 44
    private(set) var indicatorColor: String = "#FF2442"
    private(set) var activeTextColor: String = "#1F2329"
    private(set) var inactiveTextColor: String = "#8F959E"
    private(set) var value: String = ""
    private(set) var readOnly: Bool = false
    private(set) var inputAction: String = ""
    private(set) var spans: [TXRichSpan]? = nil
    private(set) var offColor: String = ""
    private(set) var onColor: String = ""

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
            spanCount: spanCount,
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

    var dividerProperties: TXGeneratedDividerProperties {
        TXGeneratedDividerProperties(
            axis: axis,
            orientation: dividerOrientation,
            thickness: thickness,
            color: dividerColor,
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

    var sliderProperties: TXGeneratedSliderProperties {
        TXGeneratedSliderProperties(
            value: sliderValue,
            min: min,
            max: max,
            step: step,
            disabled: disabled,
            description: description,
            changeAction: changeAction,
            changeEndAction: changeEndAction,
            activeTrackColor: activeTrackColor,
            inactiveTrackColor: inactiveTrackColor,
            thumbColor: thumbColor,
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

    var tabsProperties: TXGeneratedTabsProperties {
        TXGeneratedTabsProperties(
            selectedIndex: selectedIndex,
            titles: titles,
            tabBarHeight: tabBarHeight,
            changeAction: changeAction,
            indicatorColor: indicatorColor,
            activeTextColor: activeTextColor,
            inactiveTextColor: inactiveTextColor,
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

    var richTextProperties: TXGeneratedRichTextProperties {
        TXGeneratedRichTextProperties(
            spans: spans,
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

    var switchProperties: TXGeneratedSwitchProperties {
        TXGeneratedSwitchProperties(
            checked: checked,
            disabled: disabled,
            description: description,
            changeAction: changeAction,
            onColor: onColor,
            offColor: offColor,
            thumbColor: thumbColor,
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

    mutating func apply(_ component: String, domain: TXRenderOperation.Domain, name: String, value: TXPropertyInput)
        -> TXGeneratedUpdate?
    {
        let slot = txPropertySlot(component, domain, name)
        switch (domain, slot) {
        case (.style, "padding"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            padding = value.number.map { CGFloat($0) } ?? 0
            return TXGeneratedUpdate.component
        case (.style, "gap"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            gap = value.number.map { CGFloat($0) } ?? 0
            return TXGeneratedUpdate.component
        case (.style, "position"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            position = value.text ?? "relative"
            return TXGeneratedUpdate.none
        case (.style, "top"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            top = value.number.map { CGFloat($0) }
            return TXGeneratedUpdate.none
        case (.style, "right"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            right = value.number.map { CGFloat($0) }
            return TXGeneratedUpdate.none
        case (.style, "bottom"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            bottom = value.number.map { CGFloat($0) }
            return TXGeneratedUpdate.none
        case (.style, "left"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            left = value.number.map { CGFloat($0) }
            return TXGeneratedUpdate.none
        case (.style, "display"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            display = value.text ?? "flex"
            return TXGeneratedUpdate.appearance
        case (.style, "opacity"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            opacity = value.number.map { CGFloat($0) } ?? 1
            return TXGeneratedUpdate.appearance
        case (.style, "overflow"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            overflow = value.text ?? "hidden"
            return TXGeneratedUpdate.appearance
        case (.style, "backgroundColor"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            backgroundColor = value.text ?? ""
            return TXGeneratedUpdate.appearance
        case (.style, "borderRadius"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            borderTopWidth = value.number.map { CGFloat($0) }
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderRightWidth"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            borderRightWidth = value.number.map { CGFloat($0) }
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderBottomWidth"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            borderBottomWidth = value.number.map { CGFloat($0) }
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderLeftWidth"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            borderLeftWidth = value.number.map { CGFloat($0) }
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderColor"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            borderTopColor = value.text
            return TXGeneratedUpdate.appearance
        case (.style, "borderRightColor"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            borderRightColor = value.text
            return TXGeneratedUpdate.appearance
        case (.style, "borderBottomColor"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            borderBottomColor = value.text
            return TXGeneratedUpdate.appearance
        case (.style, "borderLeftColor"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            borderLeftColor = value.text
            return TXGeneratedUpdate.appearance
        case (.style, "borderStyle"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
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
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            borderTopStyle = value.text
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderRightStyle"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            borderRightStyle = value.text
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderBottomStyle"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            borderBottomStyle = value.text
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "borderLeftStyle"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            borderLeftStyle = value.text
            return TXGeneratedUpdate.componentAndAppearance
        case (.style, "boxShadow"):
            guard
                [
                    "View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll",
                    "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField",
                    "RichText", "Switch",
                ].contains(component)
            else {
                return nil
            }
            boxShadow = txParseShadowLayers(value)
            return TXGeneratedUpdate.appearance
        case (.props, "text"):
            guard ["Text", "Button"].contains(component) else { return nil }
            text = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.style, "fontSize"):
            guard ["Text", "Button", "TextField", "RichText"].contains(component) else { return nil }
            fontSize = value.number.map { CGFloat($0) } ?? 15
            return TXGeneratedUpdate.component
        case (.style, "fontWeight"):
            guard ["Text", "Button", "TextField", "RichText"].contains(component) else { return nil }
            fontWeight = value.number.map { Int($0) } ?? 400
            return TXGeneratedUpdate.component
        case (.style, "maxLines"):
            guard ["Text", "Button", "RichText"].contains(component) else { return nil }
            maxLines = value.number.map { Int($0) } ?? 0
            return TXGeneratedUpdate.component
        case (.style, "textAlign"):
            guard ["Text", "TextField", "RichText"].contains(component) else { return nil }
            textAlign = value.text ?? "left"
            return TXGeneratedUpdate.component
        case (.style, "lineHeight"):
            guard ["Text", "RichText"].contains(component) else { return nil }
            lineHeight = value.number.map { CGFloat($0) } ?? 0
            return TXGeneratedUpdate.component
        case (.style, "letterSpacing"):
            guard ["Text", "TextField", "RichText"].contains(component) else { return nil }
            letterSpacing = value.number.map { CGFloat($0) } ?? 0
            return TXGeneratedUpdate.component
        case (.style, "color"):
            guard ["Text", "Button", "TextField", "RichText"].contains(component) else { return nil }
            color = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.props, "disabled"):
            guard ["Button", "CheckBox", "Slider", "TextField", "Switch"].contains(component) else { return nil }
            disabled = value.boolean ?? false
            return TXGeneratedUpdate.interaction
        case (.props, "url"):
            guard ["Image"].contains(component) else { return nil }
            url = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.props, "placeholder"):
            guard ["Image", "TextField"].contains(component) else { return nil }
            placeholder = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.props, "description"):
            guard ["Image", "CheckBox", "Slider", "Switch"].contains(component) else { return nil }
            description = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.props, "fit"):
            guard ["Image"].contains(component) else { return nil }
            fit = value.text ?? "fill"
            return TXGeneratedUpdate.component
        case (.props, "loadAction"):
            guard ["Image"].contains(component) else { return nil }
            loadAction = value.text ?? ""
            return TXGeneratedUpdate.none
        case (.props, "errorAction"):
            guard ["Image"].contains(component) else { return nil }
            errorAction = value.text ?? ""
            return TXGeneratedUpdate.none
        case (.props, "scrollBarEnable"):
            guard ["List", "Scroll"].contains(component) else { return nil }
            scrollBarEnable = value.boolean ?? true
            return TXGeneratedUpdate.component
        case (.props, "orientation"):
            guard ["List", "Scroll"].contains(component) else { return nil }
            orientation = value.text ?? "vertical"
            return TXGeneratedUpdate.component
        case (.props, "spanCount"):
            guard ["List"].contains(component) else { return nil }
            spanCount = value.number.map { Int($0) } ?? 1
            return TXGeneratedUpdate.component
        case (.props, "label"):
            guard ["CatalogBadge"].contains(component) else { return nil }
            label = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.props, "checked"):
            guard ["CheckBox", "Switch"].contains(component) else { return nil }
            checked = value.boolean ?? false
            return TXGeneratedUpdate.component
        case (.props, "indeterminate"):
            guard ["CheckBox"].contains(component) else { return nil }
            indeterminate = value.boolean ?? false
            return TXGeneratedUpdate.component
        case (.props, "shape"):
            guard ["CheckBox"].contains(component) else { return nil }
            shape = value.text ?? "circle"
            return TXGeneratedUpdate.component
        case (.props, "changeAction"):
            guard ["CheckBox", "Slider", "Tabs", "Switch"].contains(component) else { return nil }
            changeAction = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.style, "checkedColor"):
            guard ["CheckBox"].contains(component) else { return nil }
            checkedColor = value.text ?? "#3077F1"
            return TXGeneratedUpdate.component
        case (.style, "uncheckedBorderColor"):
            guard ["CheckBox"].contains(component) else { return nil }
            uncheckedBorderColor = value.text ?? "#CCCCCC"
            return TXGeneratedUpdate.component
        case (.style, "checkmarkColor"):
            guard ["CheckBox"].contains(component) else { return nil }
            checkmarkColor = value.text ?? "#FFFFFF"
            return TXGeneratedUpdate.component
        case (.style, "disabledFillColor"):
            guard ["CheckBox"].contains(component) else { return nil }
            disabledFillColor = value.text ?? "#F2F2F2"
            return TXGeneratedUpdate.component
        case (.props, "thickness"):
            guard ["Divider"].contains(component) else { return nil }
            thickness = value.number.map { CGFloat($0) } ?? 1
            return TXGeneratedUpdate.component
        case (.props, "dividerColor"):
            guard ["Divider"].contains(component) else { return nil }
            dividerColor = value.text ?? "#E5E5E5"
            return TXGeneratedUpdate.componentAndAppearance
        case (.props, "axis"):
            guard ["Divider"].contains(component) else { return nil }
            axis = value.text ?? "horizontal"
            return TXGeneratedUpdate.component
        case (.props, "dividerOrientation"):
            guard ["Divider"].contains(component) else { return nil }
            dividerOrientation = value.text ?? "horizontal"
            return TXGeneratedUpdate.component
        case (.props, "changeEndAction"):
            guard ["Slider"].contains(component) else { return nil }
            changeEndAction = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.props, "step"):
            guard ["Slider"].contains(component) else { return nil }
            step = value.number.map { CGFloat($0) }
            return TXGeneratedUpdate.component
        case (.props, "max"):
            guard ["Slider"].contains(component) else { return nil }
            max = value.number.map { CGFloat($0) } ?? 100
            return TXGeneratedUpdate.component
        case (.props, "min"):
            guard ["Slider"].contains(component) else { return nil }
            min = value.number.map { CGFloat($0) } ?? 0
            return TXGeneratedUpdate.component
        case (.props, "sliderValue"):
            guard ["Slider"].contains(component) else { return nil }
            sliderValue = value.number.map { CGFloat($0) } ?? 0
            return TXGeneratedUpdate.component
        case (.style, "inactiveTrackColor"):
            guard ["Slider"].contains(component) else { return nil }
            inactiveTrackColor = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.style, "activeTrackColor"):
            guard ["Slider"].contains(component) else { return nil }
            activeTrackColor = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.style, "thumbColor"):
            guard ["Slider", "Switch"].contains(component) else { return nil }
            thumbColor = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.props, "selectedIndex"):
            guard ["Tabs"].contains(component) else { return nil }
            selectedIndex = value.number.map { Int($0) } ?? 0
            return TXGeneratedUpdate.component
        case (.props, "titles"):
            guard ["Tabs"].contains(component) else { return nil }
            titles = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.props, "tabBarHeight"):
            guard ["Tabs"].contains(component) else { return nil }
            tabBarHeight = value.number.map { CGFloat($0) } ?? 44
            return TXGeneratedUpdate.component
        case (.style, "indicatorColor"):
            guard ["Tabs"].contains(component) else { return nil }
            indicatorColor = value.text ?? "#FF2442"
            return TXGeneratedUpdate.component
        case (.style, "activeTextColor"):
            guard ["Tabs"].contains(component) else { return nil }
            activeTextColor = value.text ?? "#1F2329"
            return TXGeneratedUpdate.component
        case (.style, "inactiveTextColor"):
            guard ["Tabs"].contains(component) else { return nil }
            inactiveTextColor = value.text ?? "#8F959E"
            return TXGeneratedUpdate.component
        case (.props, "value"):
            guard ["TextField"].contains(component) else { return nil }
            self.value = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.props, "readOnly"):
            guard ["TextField"].contains(component) else { return nil }
            readOnly = value.boolean ?? false
            return TXGeneratedUpdate.component
        case (.props, "inputAction"):
            guard ["TextField"].contains(component) else { return nil }
            inputAction = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.props, "spans"):
            guard ["RichText"].contains(component) else { return nil }
            spans = txParseRichSpans(value)
            return TXGeneratedUpdate.component
        case (.style, "offColor"):
            guard ["Switch"].contains(component) else { return nil }
            offColor = value.text ?? ""
            return TXGeneratedUpdate.component
        case (.style, "onColor"):
            guard ["Switch"].contains(component) else { return nil }
            onColor = value.text ?? ""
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
