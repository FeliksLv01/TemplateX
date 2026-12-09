package com.templatex.android

enum class GeneratedUpdate { NONE, COMPONENT, APPEARANCE, INTERACTION, COMPONENT_AND_APPEARANCE }

internal enum class ComponentType(val wireName: String) {
    VIEW("View"),
    ROW("Row"),
    COLUMN("Column"),
    TEXT("Text"),
    BUTTON("Button"),
    IMAGE("Image"),
    CARD("Card"),
    LIST("List"),
    SCROLL("Scroll"),
    CATALOG_BADGE("CatalogBadge"),
    CATALOG_CONTAINER("CatalogContainer"),
    AUDIO_PLAYER("AudioPlayer"),
    CHECK_BOX("CheckBox"),
    CHOICE_PICKER("ChoicePicker"),
    DATE_TIME_INPUT("DateTimeInput"),
    DIVIDER("Divider"),
    ICON("Icon"),
    MODAL("Modal"),
    SLIDER("Slider"),
    TABS("Tabs"),
    TEXT_FIELD("TextField"),
    VIDEO("Video"),
    RICH_TEXT("RichText"),
    SWITCH("Switch");

    companion object {
        private val byName = entries.associateBy { it.wireName }
        fun fromWireName(name: String?): ComponentType? = byName[name]
    }
}

private fun propertySlot(component: String, domain: String, name: String) = when ("$component:$domain:$name") {
    "Divider:props:color" -> "props:dividerColor"
    "Divider:props:orientation" -> "props:dividerOrientation"
    "Slider:props:value" -> "props:sliderValue"
    else -> "$domain:$name"
}

class GeneratedNodeProperties {
    var padding: Double = 0.0
        private set
    var gap: Double = 0.0
        private set
    var position: String = "relative"
        private set
    var top: Double? = null
        private set
    var right: Double? = null
        private set
    var bottom: Double? = null
        private set
    var left: Double? = null
        private set
    var display: String = "flex"
        private set
    var opacity: Double = 1.0
        private set
    var overflow: Overflow = Overflow.HIDDEN
        private set
    var backgroundColor: String = ""
        private set
    var borderRadius: List<CornerRadius>? = null
        private set
    var borderTopLeftRadius: CornerRadius? = null
        private set
    var borderTopRightRadius: CornerRadius? = null
        private set
    var borderBottomRightRadius: CornerRadius? = null
        private set
    var borderBottomLeftRadius: CornerRadius? = null
        private set
    var borderWidth: List<Double>? = null
        private set
    var borderTopWidth: Double? = null
        private set
    var borderRightWidth: Double? = null
        private set
    var borderBottomWidth: Double? = null
        private set
    var borderLeftWidth: Double? = null
        private set
    var borderColor: List<String>? = null
        private set
    var borderTopColor: String? = null
        private set
    var borderRightColor: String? = null
        private set
    var borderBottomColor: String? = null
        private set
    var borderLeftColor: String? = null
        private set
    var borderStyle: List<String>? = null
        private set(value) {
            field = value
            decodedBorderStyle = value?.map(BorderStyle::decode)
        }
    internal var decodedBorderStyle: List<BorderStyle>? = null
        private set
    var borderTopStyle: String? = null
        private set(value) {
            field = value
            decodedBorderTopStyle = value?.let(BorderStyle::decode)
        }
    internal var decodedBorderTopStyle: BorderStyle? = null
        private set
    var borderRightStyle: String? = null
        private set(value) {
            field = value
            decodedBorderRightStyle = value?.let(BorderStyle::decode)
        }
    internal var decodedBorderRightStyle: BorderStyle? = null
        private set
    var borderBottomStyle: String? = null
        private set(value) {
            field = value
            decodedBorderBottomStyle = value?.let(BorderStyle::decode)
        }
    internal var decodedBorderBottomStyle: BorderStyle? = null
        private set
    var borderLeftStyle: String? = null
        private set(value) {
            field = value
            decodedBorderLeftStyle = value?.let(BorderStyle::decode)
        }
    internal var decodedBorderLeftStyle: BorderStyle? = null
        private set
    var boxShadow: List<ShadowLayer>? = null
        private set
    var text: String = ""
        private set
    var fontSize: Double = 15.0
        private set
    var fontWeight: Int = 400
        private set
    var maxLines: Int = 0
        private set
    var textAlign: TextAlign = TextAlign.LEFT
        private set
    var lineHeight: Double = 0.0
        private set
    var letterSpacing: Double = 0.0
        private set
    var color: String = ""
        private set
    var disabled: Boolean = false
        private set
    var url: String = ""
        private set
    var placeholder: String = ""
        private set
    var description: String = ""
        private set
    var fit: ImageFit = ImageFit.FILL
        private set
    var loadAction: String = ""
        private set
    var errorAction: String = ""
        private set
    var scrollBarEnable: Boolean = true
        private set
    var orientation: Orientation = Orientation.VERTICAL
        private set
    var spanCount: Int = 1
        private set
    var label: String = ""
        private set
    var checked: Boolean = false
        private set
    var indeterminate: Boolean = false
        private set
    var shape: CheckBoxShape = CheckBoxShape.CIRCLE
        private set
    var changeAction: String = ""
        private set
    var checkedColor: String = "#3077F1"
        private set
    var uncheckedBorderColor: String = "#CCCCCC"
        private set
    var checkmarkColor: String = "#FFFFFF"
        private set
    var disabledFillColor: String = "#F2F2F2"
        private set
    var thickness: Double = 1.0
        private set
    var dividerColor: String = "#E5E5E5"
        private set
    var axis: Orientation = Orientation.HORIZONTAL
        private set
    var dividerOrientation: Orientation = Orientation.HORIZONTAL
        private set
    var changeEndAction: String = ""
        private set
    var step: Double? = null
        private set
    var max: Double = 100.0
        private set
    var min: Double = 0.0
        private set
    var sliderValue: Double = 0.0
        private set
    var inactiveTrackColor: String = ""
        private set
    var activeTrackColor: String = ""
        private set
    var thumbColor: String = ""
        private set
    var selectedIndex: Int = 0
        private set
    var titles: String = ""
        private set
    var tabBarHeight: Double = 44.0
        private set
    var indicatorColor: String = "#FF2442"
        private set
    var activeTextColor: String = "#1F2329"
        private set
    var inactiveTextColor: String = "#8F959E"
        private set
    var value: String = ""
        private set
    var readOnly: Boolean = false
        private set
    var inputAction: String = ""
        private set
    var spans: List<RichSpan>? = null
        private set
    var offColor: String = ""
        private set
    var onColor: String = ""
        private set

    val viewProperties: GeneratedViewProperties
        get() = GeneratedViewProperties(
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val rowProperties: GeneratedRowProperties
        get() = GeneratedRowProperties(
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val columnProperties: GeneratedColumnProperties
        get() = GeneratedColumnProperties(
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val textProperties: GeneratedTextProperties
        get() = GeneratedTextProperties(
            text = text,
            fontSize = fontSize,
            fontWeight = fontWeight,
            maxLines = maxLines,
            textAlign = textAlign,
            lineHeight = lineHeight,
            letterSpacing = letterSpacing,
            color = color,
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val buttonProperties: GeneratedButtonProperties
        get() = GeneratedButtonProperties(
            text = text,
            disabled = disabled,
            fontSize = fontSize,
            fontWeight = fontWeight,
            maxLines = maxLines,
            color = color,
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val imageProperties: GeneratedImageProperties
        get() = GeneratedImageProperties(
            url = url,
            placeholder = placeholder,
            description = description,
            fit = fit,
            loadAction = loadAction,
            errorAction = errorAction,
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val cardProperties: GeneratedCardProperties
        get() = GeneratedCardProperties(
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val listProperties: GeneratedListProperties
        get() = GeneratedListProperties(
            orientation = orientation,
            scrollBarEnable = scrollBarEnable,
            spanCount = spanCount,
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val scrollProperties: GeneratedScrollProperties
        get() = GeneratedScrollProperties(
            orientation = orientation,
            scrollBarEnable = scrollBarEnable,
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val catalogBadgeProperties: GeneratedCatalogBadgeProperties
        get() = GeneratedCatalogBadgeProperties(
            label = label,
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val catalogContainerProperties: GeneratedCatalogContainerProperties
        get() = GeneratedCatalogContainerProperties(
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val checkBoxProperties: GeneratedCheckBoxProperties
        get() = GeneratedCheckBoxProperties(
            checked = checked,
            indeterminate = indeterminate,
            disabled = disabled,
            shape = shape,
            description = description,
            changeAction = changeAction,
            checkedColor = checkedColor,
            uncheckedBorderColor = uncheckedBorderColor,
            checkmarkColor = checkmarkColor,
            disabledFillColor = disabledFillColor,
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val dividerProperties: GeneratedDividerProperties
        get() = GeneratedDividerProperties(
            axis = axis,
            orientation = dividerOrientation,
            thickness = thickness,
            color = dividerColor,
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val sliderProperties: GeneratedSliderProperties
        get() = GeneratedSliderProperties(
            value = sliderValue,
            min = min,
            max = max,
            step = step,
            disabled = disabled,
            description = description,
            changeAction = changeAction,
            changeEndAction = changeEndAction,
            activeTrackColor = activeTrackColor,
            inactiveTrackColor = inactiveTrackColor,
            thumbColor = thumbColor,
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val tabsProperties: GeneratedTabsProperties
        get() = GeneratedTabsProperties(
            selectedIndex = selectedIndex,
            titles = titles,
            tabBarHeight = tabBarHeight,
            changeAction = changeAction,
            indicatorColor = indicatorColor,
            activeTextColor = activeTextColor,
            inactiveTextColor = inactiveTextColor,
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val textFieldProperties: GeneratedTextFieldProperties
        get() = GeneratedTextFieldProperties(
            value = value,
            placeholder = placeholder,
            disabled = disabled,
            readOnly = readOnly,
            inputAction = inputAction,
            fontSize = fontSize,
            fontWeight = fontWeight,
            color = color,
            textAlign = textAlign,
            letterSpacing = letterSpacing,
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val richTextProperties: GeneratedRichTextProperties
        get() = GeneratedRichTextProperties(
            spans = spans,
            fontSize = fontSize,
            fontWeight = fontWeight,
            maxLines = maxLines,
            textAlign = textAlign,
            lineHeight = lineHeight,
            letterSpacing = letterSpacing,
            color = color,
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    val switchProperties: GeneratedSwitchProperties
        get() = GeneratedSwitchProperties(
            checked = checked,
            disabled = disabled,
            description = description,
            changeAction = changeAction,
            onColor = onColor,
            offColor = offColor,
            thumbColor = thumbColor,
            padding = padding,
            gap = gap,
            overflow = overflow,
            position = position,
            top = top,
            right = right,
            bottom = bottom,
            left = left,
            opacity = opacity,
            display = display,
            backgroundColor = backgroundColor,
            borderRadius = borderRadius,
            borderTopLeftRadius = borderTopLeftRadius,
            borderTopRightRadius = borderTopRightRadius,
            borderBottomRightRadius = borderBottomRightRadius,
            borderBottomLeftRadius = borderBottomLeftRadius,
            borderWidth = borderWidth,
            borderTopWidth = borderTopWidth,
            borderRightWidth = borderRightWidth,
            borderBottomWidth = borderBottomWidth,
            borderLeftWidth = borderLeftWidth,
            borderColor = borderColor,
            borderTopColor = borderTopColor,
            borderRightColor = borderRightColor,
            borderBottomColor = borderBottomColor,
            borderLeftColor = borderLeftColor,
            borderStyle = borderStyle,
            borderTopStyle = borderTopStyle,
            borderRightStyle = borderRightStyle,
            borderBottomStyle = borderBottomStyle,
            borderLeftStyle = borderLeftStyle,
            boxShadow = boxShadow
        )

    fun apply(component: String, domain: String, name: String, value: Any?): GeneratedUpdate? = when (propertySlot(component, domain, name)) {
        "style:padding" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { padding = (value as? Number)?.toDouble() ?: 0.0; GeneratedUpdate.COMPONENT } else null
        "style:gap" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { gap = (value as? Number)?.toDouble() ?: 0.0; GeneratedUpdate.COMPONENT } else null
        "style:position" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { position = (value as? String) ?: "relative"; GeneratedUpdate.NONE } else null
        "style:top" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { top = parseOptionalNumber(value); GeneratedUpdate.NONE } else null
        "style:right" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { right = parseOptionalNumber(value); GeneratedUpdate.NONE } else null
        "style:bottom" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { bottom = parseOptionalNumber(value); GeneratedUpdate.NONE } else null
        "style:left" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { left = parseOptionalNumber(value); GeneratedUpdate.NONE } else null
        "style:display" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { display = (value as? String) ?: "flex"; GeneratedUpdate.APPEARANCE } else null
        "style:opacity" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { opacity = (value as? Number)?.toDouble() ?: 1.0; GeneratedUpdate.APPEARANCE } else null
        "style:overflow" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { overflow = Overflow.fromWireName(value as? String) ?: Overflow.HIDDEN; GeneratedUpdate.APPEARANCE } else null
        "style:backgroundColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { backgroundColor = (value as? String) ?: ""; GeneratedUpdate.APPEARANCE } else null
        "style:borderRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderRadius = parseCornerRadii(value); GeneratedUpdate.APPEARANCE } else null
        "style:borderTopLeftRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderTopLeftRadius = parseCornerRadius(value); GeneratedUpdate.APPEARANCE } else null
        "style:borderTopRightRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderTopRightRadius = parseCornerRadius(value); GeneratedUpdate.APPEARANCE } else null
        "style:borderBottomRightRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderBottomRightRadius = parseCornerRadius(value); GeneratedUpdate.APPEARANCE } else null
        "style:borderBottomLeftRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderBottomLeftRadius = parseCornerRadius(value); GeneratedUpdate.APPEARANCE } else null
        "style:borderWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderWidth = parseEdgeNumbers(value); GeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderTopWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderTopWidth = parseOptionalNumber(value); GeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderRightWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderRightWidth = parseOptionalNumber(value); GeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderBottomWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderBottomWidth = parseOptionalNumber(value); GeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderLeftWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderLeftWidth = parseOptionalNumber(value); GeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderColor = parseEdgeStrings(value); GeneratedUpdate.APPEARANCE } else null
        "style:borderTopColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderTopColor = parseOptionalString(value); GeneratedUpdate.APPEARANCE } else null
        "style:borderRightColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderRightColor = parseOptionalString(value); GeneratedUpdate.APPEARANCE } else null
        "style:borderBottomColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderBottomColor = parseOptionalString(value); GeneratedUpdate.APPEARANCE } else null
        "style:borderLeftColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderLeftColor = parseOptionalString(value); GeneratedUpdate.APPEARANCE } else null
        "style:borderStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderStyle = parseEdgeStrings(value); GeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderTopStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderTopStyle = parseOptionalString(value); GeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderRightStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderRightStyle = parseOptionalString(value); GeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderBottomStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderBottomStyle = parseOptionalString(value); GeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderLeftStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { borderLeftStyle = parseOptionalString(value); GeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:boxShadow" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "Divider", "Slider", "Tabs", "TextField", "RichText", "Switch")) { boxShadow = parseShadowLayers(value); GeneratedUpdate.APPEARANCE } else null
        "props:text" -> if (component in setOf("Text", "Button")) { text = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "style:fontSize" -> if (component in setOf("Text", "Button", "TextField", "RichText")) { fontSize = (value as? Number)?.toDouble() ?: 15.0; GeneratedUpdate.COMPONENT } else null
        "style:fontWeight" -> if (component in setOf("Text", "Button", "TextField", "RichText")) { fontWeight = (value as? Number)?.toInt() ?: 400; GeneratedUpdate.COMPONENT } else null
        "style:maxLines" -> if (component in setOf("Text", "Button", "RichText")) { maxLines = (value as? Number)?.toInt() ?: 0; GeneratedUpdate.COMPONENT } else null
        "style:textAlign" -> if (component in setOf("Text", "TextField", "RichText")) { textAlign = TextAlign.fromWireName(value as? String) ?: TextAlign.LEFT; GeneratedUpdate.COMPONENT } else null
        "style:lineHeight" -> if (component in setOf("Text", "RichText")) { lineHeight = (value as? Number)?.toDouble() ?: 0.0; GeneratedUpdate.COMPONENT } else null
        "style:letterSpacing" -> if (component in setOf("Text", "TextField", "RichText")) { letterSpacing = (value as? Number)?.toDouble() ?: 0.0; GeneratedUpdate.COMPONENT } else null
        "style:color" -> if (component in setOf("Text", "Button", "TextField", "RichText")) { color = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "props:disabled" -> if (component in setOf("Button", "CheckBox", "Slider", "TextField", "Switch")) { disabled = (value as? Boolean) ?: false; GeneratedUpdate.INTERACTION } else null
        "props:url" -> if (component in setOf("Image")) { url = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "props:placeholder" -> if (component in setOf("Image", "TextField")) { placeholder = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "props:description" -> if (component in setOf("Image", "CheckBox", "Slider", "Switch")) { description = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "props:fit" -> if (component in setOf("Image")) { fit = ImageFit.fromWireName(value as? String) ?: ImageFit.FILL; GeneratedUpdate.COMPONENT } else null
        "props:loadAction" -> if (component in setOf("Image")) { loadAction = (value as? String) ?: ""; GeneratedUpdate.NONE } else null
        "props:errorAction" -> if (component in setOf("Image")) { errorAction = (value as? String) ?: ""; GeneratedUpdate.NONE } else null
        "props:scrollBarEnable" -> if (component in setOf("List", "Scroll")) { scrollBarEnable = (value as? Boolean) ?: true; GeneratedUpdate.COMPONENT } else null
        "props:orientation" -> if (component in setOf("List", "Scroll")) { orientation = Orientation.fromWireName(value as? String) ?: Orientation.VERTICAL; GeneratedUpdate.COMPONENT } else null
        "props:spanCount" -> if (component in setOf("List")) { spanCount = (value as? Number)?.toInt() ?: 1; GeneratedUpdate.COMPONENT } else null
        "props:label" -> if (component in setOf("CatalogBadge")) { label = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "props:checked" -> if (component in setOf("CheckBox", "Switch")) { checked = (value as? Boolean) ?: false; GeneratedUpdate.COMPONENT } else null
        "props:indeterminate" -> if (component in setOf("CheckBox")) { indeterminate = (value as? Boolean) ?: false; GeneratedUpdate.COMPONENT } else null
        "props:shape" -> if (component in setOf("CheckBox")) { shape = CheckBoxShape.fromWireName(value as? String) ?: CheckBoxShape.CIRCLE; GeneratedUpdate.COMPONENT } else null
        "props:changeAction" -> if (component in setOf("CheckBox", "Slider", "Tabs", "Switch")) { changeAction = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "style:checkedColor" -> if (component in setOf("CheckBox")) { checkedColor = (value as? String) ?: "#3077F1"; GeneratedUpdate.COMPONENT } else null
        "style:uncheckedBorderColor" -> if (component in setOf("CheckBox")) { uncheckedBorderColor = (value as? String) ?: "#CCCCCC"; GeneratedUpdate.COMPONENT } else null
        "style:checkmarkColor" -> if (component in setOf("CheckBox")) { checkmarkColor = (value as? String) ?: "#FFFFFF"; GeneratedUpdate.COMPONENT } else null
        "style:disabledFillColor" -> if (component in setOf("CheckBox")) { disabledFillColor = (value as? String) ?: "#F2F2F2"; GeneratedUpdate.COMPONENT } else null
        "props:thickness" -> if (component in setOf("Divider")) { thickness = (value as? Number)?.toDouble() ?: 1.0; GeneratedUpdate.COMPONENT } else null
        "props:dividerColor" -> if (component in setOf("Divider")) { dividerColor = (value as? String) ?: "#E5E5E5"; GeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "props:axis" -> if (component in setOf("Divider")) { axis = Orientation.fromWireName(value as? String) ?: Orientation.HORIZONTAL; GeneratedUpdate.COMPONENT } else null
        "props:dividerOrientation" -> if (component in setOf("Divider")) { dividerOrientation = Orientation.fromWireName(value as? String) ?: Orientation.HORIZONTAL; GeneratedUpdate.COMPONENT } else null
        "props:changeEndAction" -> if (component in setOf("Slider")) { changeEndAction = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "props:step" -> if (component in setOf("Slider")) { step = parseOptionalNumber(value); GeneratedUpdate.COMPONENT } else null
        "props:max" -> if (component in setOf("Slider")) { max = (value as? Number)?.toDouble() ?: 100.0; GeneratedUpdate.COMPONENT } else null
        "props:min" -> if (component in setOf("Slider")) { min = (value as? Number)?.toDouble() ?: 0.0; GeneratedUpdate.COMPONENT } else null
        "props:sliderValue" -> if (component in setOf("Slider")) { sliderValue = (value as? Number)?.toDouble() ?: 0.0; GeneratedUpdate.COMPONENT } else null
        "style:inactiveTrackColor" -> if (component in setOf("Slider")) { inactiveTrackColor = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "style:activeTrackColor" -> if (component in setOf("Slider")) { activeTrackColor = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "style:thumbColor" -> if (component in setOf("Slider", "Switch")) { thumbColor = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "props:selectedIndex" -> if (component in setOf("Tabs")) { selectedIndex = (value as? Number)?.toInt() ?: 0; GeneratedUpdate.COMPONENT } else null
        "props:titles" -> if (component in setOf("Tabs")) { titles = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "props:tabBarHeight" -> if (component in setOf("Tabs")) { tabBarHeight = (value as? Number)?.toDouble() ?: 44.0; GeneratedUpdate.COMPONENT } else null
        "style:indicatorColor" -> if (component in setOf("Tabs")) { indicatorColor = (value as? String) ?: "#FF2442"; GeneratedUpdate.COMPONENT } else null
        "style:activeTextColor" -> if (component in setOf("Tabs")) { activeTextColor = (value as? String) ?: "#1F2329"; GeneratedUpdate.COMPONENT } else null
        "style:inactiveTextColor" -> if (component in setOf("Tabs")) { inactiveTextColor = (value as? String) ?: "#8F959E"; GeneratedUpdate.COMPONENT } else null
        "props:value" -> if (component in setOf("TextField")) { this.value = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "props:readOnly" -> if (component in setOf("TextField")) { readOnly = (value as? Boolean) ?: false; GeneratedUpdate.COMPONENT } else null
        "props:inputAction" -> if (component in setOf("TextField")) { inputAction = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "props:spans" -> if (component in setOf("RichText")) { spans = parseRichSpans(value); GeneratedUpdate.COMPONENT } else null
        "style:offColor" -> if (component in setOf("Switch")) { offColor = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        "style:onColor" -> if (component in setOf("Switch")) { onColor = (value as? String) ?: ""; GeneratedUpdate.COMPONENT } else null
        else -> null
    }
}

internal object GeneratedCatalogManifest {
    fun value(name: String): String? = when (name) {
        "CatalogBadge" -> "{\"name\":\"CatalogBadge\",\"props\":{\"label\":\"string\"},\"children\":false}"
        "CatalogContainer" -> "{\"name\":\"CatalogContainer\",\"props\":{},\"children\":true}"
        else -> null
    }
}

sealed interface CatalogProps

internal fun txCatalogProps(name: String, source: GeneratedNodeProperties): CatalogProps? = when (name) {
    "CatalogBadge" -> CatalogBadgeProps(label = source.label)
    "CatalogContainer" -> CatalogContainerProps()
    else -> null
}
