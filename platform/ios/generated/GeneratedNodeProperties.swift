import CoreGraphics

enum GeneratedUpdate {
    case none, component, appearance, interaction, componentAndAppearance
}

enum ComponentType: String {
    case view = "View"
    case row = "Row"
    case column = "Column"
    case text = "Text"
    case button = "Button"
    case image = "Image"
    case card = "Card"
    case list = "List"
    case scroll = "Scroll"
    case catalogBadge = "CatalogBadge"
    case catalogContainer = "CatalogContainer"
    case audioPlayer = "AudioPlayer"
    case checkBox = "CheckBox"
    case choicePicker = "ChoicePicker"
    case dateTimeInput = "DateTimeInput"
    case divider = "Divider"
    case icon = "Icon"
    case modal = "Modal"
    case slider = "Slider"
    case tabs = "Tabs"
    case textField = "TextField"
    case video = "Video"
    case richText = "RichText"
    case `switch` = "Switch"
}

private func txPropertySlot(_ component: String, _ domain: RenderOperation.Domain, _ name: String) -> String {
    switch (component, domain, name) {
    case ("Divider", .props, "color"): return "dividerColor"
    case ("Divider", .props, "orientation"): return "dividerOrientation"
    case ("Slider", .props, "value"): return "sliderValue"
    default: return name
    }
}

struct GeneratedNodeProperties {
    private(set) var padding: CGFloat = 0
    private(set) var gap: CGFloat = 0
    private(set) var position: String = "relative"
    private(set) var top: CGFloat? = nil
    private(set) var right: CGFloat? = nil
    private(set) var bottom: CGFloat? = nil
    private(set) var left: CGFloat? = nil
    private(set) var display: String = "flex"
    private(set) var opacity: CGFloat = 1
    private(set) var overflow: Overflow = .hidden
    private(set) var backgroundColor: String = ""
    private(set) var borderRadius: [CornerRadius]? = nil
    private(set) var borderTopLeftRadius: CornerRadius? = nil
    private(set) var borderTopRightRadius: CornerRadius? = nil
    private(set) var borderBottomRightRadius: CornerRadius? = nil
    private(set) var borderBottomLeftRadius: CornerRadius? = nil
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
    private(set) var borderStyle: [String]? = nil {
        didSet { decodedBorderStyle = borderStyle?.map { BorderStyle(rawValue: $0) ?? .unknown } }
    }
    private(set) var decodedBorderStyle: [BorderStyle]?
    private(set) var borderTopStyle: String? = nil {
        didSet { decodedBorderTopStyle = borderTopStyle.map { BorderStyle(rawValue: $0) ?? .unknown } }
    }
    private(set) var decodedBorderTopStyle: BorderStyle?
    private(set) var borderRightStyle: String? = nil {
        didSet { decodedBorderRightStyle = borderRightStyle.map { BorderStyle(rawValue: $0) ?? .unknown } }
    }
    private(set) var decodedBorderRightStyle: BorderStyle?
    private(set) var borderBottomStyle: String? = nil {
        didSet { decodedBorderBottomStyle = borderBottomStyle.map { BorderStyle(rawValue: $0) ?? .unknown } }
    }
    private(set) var decodedBorderBottomStyle: BorderStyle?
    private(set) var borderLeftStyle: String? = nil {
        didSet { decodedBorderLeftStyle = borderLeftStyle.map { BorderStyle(rawValue: $0) ?? .unknown } }
    }
    private(set) var decodedBorderLeftStyle: BorderStyle?
    private(set) var boxShadow: [ShadowLayer]? = nil
    private(set) var text: String = ""
    private(set) var fontSize: CGFloat = 15
    private(set) var fontWeight: Int = 400
    private(set) var maxLines: Int = 0
    private(set) var textAlign: TextAlign = .left
    private(set) var lineHeight: CGFloat = 0
    private(set) var letterSpacing: CGFloat = 0
    private(set) var color: String = ""
    private(set) var disabled: Bool = false
    private(set) var url: String = ""
    private(set) var placeholder: String = ""
    private(set) var description: String = ""
    private(set) var fit: ImageFit = .fill
    private(set) var loadAction: String = ""
    private(set) var errorAction: String = ""
    private(set) var scrollBarEnable: Bool = true
    private(set) var orientation: Orientation = .vertical
    private(set) var spanCount: Int = 1
    private(set) var label: String = ""
    private(set) var checked: Bool = false
    private(set) var indeterminate: Bool = false
    private(set) var shape: CheckBoxShape = .circle
    private(set) var changeAction: String = ""
    private(set) var checkedColor: String = "#3077F1"
    private(set) var uncheckedBorderColor: String = "#CCCCCC"
    private(set) var checkmarkColor: String = "#FFFFFF"
    private(set) var disabledFillColor: String = "#F2F2F2"
    private(set) var thickness: CGFloat = 1
    private(set) var dividerColor: String = "#E5E5E5"
    private(set) var axis: Orientation = .horizontal
    private(set) var dividerOrientation: Orientation = .horizontal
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
    private(set) var spans: [RichSpan]? = nil
    private(set) var offColor: String = ""
    private(set) var onColor: String = ""

    var viewProperties: GeneratedViewProperties {
        GeneratedViewProperties(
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

    var rowProperties: GeneratedRowProperties {
        GeneratedRowProperties(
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

    var columnProperties: GeneratedColumnProperties {
        GeneratedColumnProperties(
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

    var textProperties: GeneratedTextProperties {
        GeneratedTextProperties(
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

    var buttonProperties: GeneratedButtonProperties {
        GeneratedButtonProperties(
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

    var imageProperties: GeneratedImageProperties {
        GeneratedImageProperties(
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

    var cardProperties: GeneratedCardProperties {
        GeneratedCardProperties(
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

    var listProperties: GeneratedListProperties {
        GeneratedListProperties(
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

    var scrollProperties: GeneratedScrollProperties {
        GeneratedScrollProperties(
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

    var catalogBadgeProperties: GeneratedCatalogBadgeProperties {
        GeneratedCatalogBadgeProperties(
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

    var catalogContainerProperties: GeneratedCatalogContainerProperties {
        GeneratedCatalogContainerProperties(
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

    var checkBoxProperties: GeneratedCheckBoxProperties {
        GeneratedCheckBoxProperties(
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

    var dividerProperties: GeneratedDividerProperties {
        GeneratedDividerProperties(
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

    var sliderProperties: GeneratedSliderProperties {
        GeneratedSliderProperties(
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

    var tabsProperties: GeneratedTabsProperties {
        GeneratedTabsProperties(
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

    var textFieldProperties: GeneratedTextFieldProperties {
        GeneratedTextFieldProperties(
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

    var richTextProperties: GeneratedRichTextProperties {
        GeneratedRichTextProperties(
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

    var switchProperties: GeneratedSwitchProperties {
        GeneratedSwitchProperties(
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

    mutating func apply(_ component: String, domain: RenderOperation.Domain, name: String, value: PropertyInput)
        -> GeneratedUpdate?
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
            return GeneratedUpdate.component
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
            return GeneratedUpdate.component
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
            return GeneratedUpdate.none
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
            return GeneratedUpdate.none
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
            return GeneratedUpdate.none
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
            return GeneratedUpdate.none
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
            return GeneratedUpdate.none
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
            return GeneratedUpdate.appearance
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
            return GeneratedUpdate.appearance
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
            overflow = value.text.flatMap(Overflow.init(rawValue:)) ?? .hidden
            return GeneratedUpdate.appearance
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
            return GeneratedUpdate.appearance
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
            return GeneratedUpdate.appearance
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
            return GeneratedUpdate.appearance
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
            return GeneratedUpdate.appearance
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
            return GeneratedUpdate.appearance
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
            return GeneratedUpdate.appearance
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
            return GeneratedUpdate.componentAndAppearance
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
            return GeneratedUpdate.componentAndAppearance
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
            return GeneratedUpdate.componentAndAppearance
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
            return GeneratedUpdate.componentAndAppearance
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
            return GeneratedUpdate.componentAndAppearance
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
            return GeneratedUpdate.appearance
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
            return GeneratedUpdate.appearance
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
            return GeneratedUpdate.appearance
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
            return GeneratedUpdate.appearance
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
            return GeneratedUpdate.appearance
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
            return GeneratedUpdate.componentAndAppearance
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
            return GeneratedUpdate.componentAndAppearance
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
            return GeneratedUpdate.componentAndAppearance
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
            return GeneratedUpdate.componentAndAppearance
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
            return GeneratedUpdate.componentAndAppearance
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
            return GeneratedUpdate.appearance
        case (.props, "text"):
            guard ["Text", "Button"].contains(component) else { return nil }
            text = value.text ?? ""
            return GeneratedUpdate.component
        case (.style, "fontSize"):
            guard ["Text", "Button", "TextField", "RichText"].contains(component) else { return nil }
            fontSize = value.number.map { CGFloat($0) } ?? 15
            return GeneratedUpdate.component
        case (.style, "fontWeight"):
            guard ["Text", "Button", "TextField", "RichText"].contains(component) else { return nil }
            fontWeight = value.number.map { Int($0) } ?? 400
            return GeneratedUpdate.component
        case (.style, "maxLines"):
            guard ["Text", "Button", "RichText"].contains(component) else { return nil }
            maxLines = value.number.map { Int($0) } ?? 0
            return GeneratedUpdate.component
        case (.style, "textAlign"):
            guard ["Text", "TextField", "RichText"].contains(component) else { return nil }
            textAlign = value.text.flatMap(TextAlign.init(rawValue:)) ?? .left
            return GeneratedUpdate.component
        case (.style, "lineHeight"):
            guard ["Text", "RichText"].contains(component) else { return nil }
            lineHeight = value.number.map { CGFloat($0) } ?? 0
            return GeneratedUpdate.component
        case (.style, "letterSpacing"):
            guard ["Text", "TextField", "RichText"].contains(component) else { return nil }
            letterSpacing = value.number.map { CGFloat($0) } ?? 0
            return GeneratedUpdate.component
        case (.style, "color"):
            guard ["Text", "Button", "TextField", "RichText"].contains(component) else { return nil }
            color = value.text ?? ""
            return GeneratedUpdate.component
        case (.props, "disabled"):
            guard ["Button", "CheckBox", "Slider", "TextField", "Switch"].contains(component) else { return nil }
            disabled = value.boolean ?? false
            return GeneratedUpdate.interaction
        case (.props, "url"):
            guard ["Image"].contains(component) else { return nil }
            url = value.text ?? ""
            return GeneratedUpdate.component
        case (.props, "placeholder"):
            guard ["Image", "TextField"].contains(component) else { return nil }
            placeholder = value.text ?? ""
            return GeneratedUpdate.component
        case (.props, "description"):
            guard ["Image", "CheckBox", "Slider", "Switch"].contains(component) else { return nil }
            description = value.text ?? ""
            return GeneratedUpdate.component
        case (.props, "fit"):
            guard ["Image"].contains(component) else { return nil }
            fit = value.text.flatMap(ImageFit.init(rawValue:)) ?? .fill
            return GeneratedUpdate.component
        case (.props, "loadAction"):
            guard ["Image"].contains(component) else { return nil }
            loadAction = value.text ?? ""
            return GeneratedUpdate.none
        case (.props, "errorAction"):
            guard ["Image"].contains(component) else { return nil }
            errorAction = value.text ?? ""
            return GeneratedUpdate.none
        case (.props, "scrollBarEnable"):
            guard ["List", "Scroll"].contains(component) else { return nil }
            scrollBarEnable = value.boolean ?? true
            return GeneratedUpdate.component
        case (.props, "orientation"):
            guard ["List", "Scroll"].contains(component) else { return nil }
            orientation = value.text.flatMap(Orientation.init(rawValue:)) ?? .vertical
            return GeneratedUpdate.component
        case (.props, "spanCount"):
            guard ["List"].contains(component) else { return nil }
            spanCount = value.number.map { Int($0) } ?? 1
            return GeneratedUpdate.component
        case (.props, "label"):
            guard ["CatalogBadge"].contains(component) else { return nil }
            label = value.text ?? ""
            return GeneratedUpdate.component
        case (.props, "checked"):
            guard ["CheckBox", "Switch"].contains(component) else { return nil }
            checked = value.boolean ?? false
            return GeneratedUpdate.component
        case (.props, "indeterminate"):
            guard ["CheckBox"].contains(component) else { return nil }
            indeterminate = value.boolean ?? false
            return GeneratedUpdate.component
        case (.props, "shape"):
            guard ["CheckBox"].contains(component) else { return nil }
            shape = value.text.flatMap(CheckBoxShape.init(rawValue:)) ?? .circle
            return GeneratedUpdate.component
        case (.props, "changeAction"):
            guard ["CheckBox", "Slider", "Tabs", "Switch"].contains(component) else { return nil }
            changeAction = value.text ?? ""
            return GeneratedUpdate.component
        case (.style, "checkedColor"):
            guard ["CheckBox"].contains(component) else { return nil }
            checkedColor = value.text ?? "#3077F1"
            return GeneratedUpdate.component
        case (.style, "uncheckedBorderColor"):
            guard ["CheckBox"].contains(component) else { return nil }
            uncheckedBorderColor = value.text ?? "#CCCCCC"
            return GeneratedUpdate.component
        case (.style, "checkmarkColor"):
            guard ["CheckBox"].contains(component) else { return nil }
            checkmarkColor = value.text ?? "#FFFFFF"
            return GeneratedUpdate.component
        case (.style, "disabledFillColor"):
            guard ["CheckBox"].contains(component) else { return nil }
            disabledFillColor = value.text ?? "#F2F2F2"
            return GeneratedUpdate.component
        case (.props, "thickness"):
            guard ["Divider"].contains(component) else { return nil }
            thickness = value.number.map { CGFloat($0) } ?? 1
            return GeneratedUpdate.component
        case (.props, "dividerColor"):
            guard ["Divider"].contains(component) else { return nil }
            dividerColor = value.text ?? "#E5E5E5"
            return GeneratedUpdate.componentAndAppearance
        case (.props, "axis"):
            guard ["Divider"].contains(component) else { return nil }
            axis = value.text.flatMap(Orientation.init(rawValue:)) ?? .horizontal
            return GeneratedUpdate.component
        case (.props, "dividerOrientation"):
            guard ["Divider"].contains(component) else { return nil }
            dividerOrientation = value.text.flatMap(Orientation.init(rawValue:)) ?? .horizontal
            return GeneratedUpdate.component
        case (.props, "changeEndAction"):
            guard ["Slider"].contains(component) else { return nil }
            changeEndAction = value.text ?? ""
            return GeneratedUpdate.component
        case (.props, "step"):
            guard ["Slider"].contains(component) else { return nil }
            step = value.number.map { CGFloat($0) }
            return GeneratedUpdate.component
        case (.props, "max"):
            guard ["Slider"].contains(component) else { return nil }
            max = value.number.map { CGFloat($0) } ?? 100
            return GeneratedUpdate.component
        case (.props, "min"):
            guard ["Slider"].contains(component) else { return nil }
            min = value.number.map { CGFloat($0) } ?? 0
            return GeneratedUpdate.component
        case (.props, "sliderValue"):
            guard ["Slider"].contains(component) else { return nil }
            sliderValue = value.number.map { CGFloat($0) } ?? 0
            return GeneratedUpdate.component
        case (.style, "inactiveTrackColor"):
            guard ["Slider"].contains(component) else { return nil }
            inactiveTrackColor = value.text ?? ""
            return GeneratedUpdate.component
        case (.style, "activeTrackColor"):
            guard ["Slider"].contains(component) else { return nil }
            activeTrackColor = value.text ?? ""
            return GeneratedUpdate.component
        case (.style, "thumbColor"):
            guard ["Slider", "Switch"].contains(component) else { return nil }
            thumbColor = value.text ?? ""
            return GeneratedUpdate.component
        case (.props, "selectedIndex"):
            guard ["Tabs"].contains(component) else { return nil }
            selectedIndex = value.number.map { Int($0) } ?? 0
            return GeneratedUpdate.component
        case (.props, "titles"):
            guard ["Tabs"].contains(component) else { return nil }
            titles = value.text ?? ""
            return GeneratedUpdate.component
        case (.props, "tabBarHeight"):
            guard ["Tabs"].contains(component) else { return nil }
            tabBarHeight = value.number.map { CGFloat($0) } ?? 44
            return GeneratedUpdate.component
        case (.style, "indicatorColor"):
            guard ["Tabs"].contains(component) else { return nil }
            indicatorColor = value.text ?? "#FF2442"
            return GeneratedUpdate.component
        case (.style, "activeTextColor"):
            guard ["Tabs"].contains(component) else { return nil }
            activeTextColor = value.text ?? "#1F2329"
            return GeneratedUpdate.component
        case (.style, "inactiveTextColor"):
            guard ["Tabs"].contains(component) else { return nil }
            inactiveTextColor = value.text ?? "#8F959E"
            return GeneratedUpdate.component
        case (.props, "value"):
            guard ["TextField"].contains(component) else { return nil }
            self.value = value.text ?? ""
            return GeneratedUpdate.component
        case (.props, "readOnly"):
            guard ["TextField"].contains(component) else { return nil }
            readOnly = value.boolean ?? false
            return GeneratedUpdate.component
        case (.props, "inputAction"):
            guard ["TextField"].contains(component) else { return nil }
            inputAction = value.text ?? ""
            return GeneratedUpdate.component
        case (.props, "spans"):
            guard ["RichText"].contains(component) else { return nil }
            spans = txParseRichSpans(value)
            return GeneratedUpdate.component
        case (.style, "offColor"):
            guard ["Switch"].contains(component) else { return nil }
            offColor = value.text ?? ""
            return GeneratedUpdate.component
        case (.style, "onColor"):
            guard ["Switch"].contains(component) else { return nil }
            onColor = value.text ?? ""
            return GeneratedUpdate.component
        default: return nil
        }
    }
}

enum GeneratedCatalogManifest {
    static func value(for name: String) -> String? {
        switch name {
        case "CatalogBadge": return "{\"name\":\"CatalogBadge\",\"props\":{\"label\":\"string\"},\"children\":false}"
        case "CatalogContainer": return "{\"name\":\"CatalogContainer\",\"props\":{},\"children\":true}"
        default: return nil
        }
    }
}

extension CatalogBadgeProps {

    init(_ source: GeneratedNodeProperties) {
        label = source.label
    }
}

extension CatalogContainerProps {

    init(_ source: GeneratedNodeProperties) {
    }
}

public enum CatalogProps {
    case catalogBadge(CatalogBadgeProps)
    case catalogContainer(CatalogContainerProps)
}

func txCatalogProps(_ name: String, _ source: GeneratedNodeProperties) -> CatalogProps? {
    switch name {
    case "CatalogBadge": return .catalogBadge(CatalogBadgeProps(source))
    case "CatalogContainer": return .catalogContainer(CatalogContainerProps(source))
    default: return nil
    }
}
