package com.templatex.android

enum class TXGeneratedUpdate { NONE, COMPONENT, APPEARANCE, INTERACTION, COMPONENT_AND_APPEARANCE }

class TXGeneratedNodeProperties {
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
    var overflow: String = "hidden"
        private set
    var backgroundColor: String = ""
        private set
    var borderRadius: List<TXCornerRadius>? = null
        private set
    var borderTopLeftRadius: TXCornerRadius? = null
        private set
    var borderTopRightRadius: TXCornerRadius? = null
        private set
    var borderBottomRightRadius: TXCornerRadius? = null
        private set
    var borderBottomLeftRadius: TXCornerRadius? = null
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
        private set
    var borderTopStyle: String? = null
        private set
    var borderRightStyle: String? = null
        private set
    var borderBottomStyle: String? = null
        private set
    var borderLeftStyle: String? = null
        private set
    var boxShadow: List<TXShadowLayer>? = null
        private set
    var text: String = ""
        private set
    var fontSize: Double = 15.0
        private set
    var fontWeight: Int = 400
        private set
    var maxLines: Int = 0
        private set
    var textAlign: String = "left"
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
    var fit: String = "fill"
        private set
    var loadAction: String = ""
        private set
    var errorAction: String = ""
        private set
    var scrollBarEnable: Boolean = true
        private set
    var orientation: String = "vertical"
        private set
    var label: String = ""
        private set
    var checked: Boolean = false
        private set
    var indeterminate: Boolean = false
        private set
    var shape: String = "circle"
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
    var value: String = ""
        private set
    var readOnly: Boolean = false
        private set
    var inputAction: String = ""
        private set
    var spans: List<TXRichSpan>? = null
        private set

    val viewProperties: TXGeneratedViewProperties
        get() = TXGeneratedViewProperties(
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

    val rowProperties: TXGeneratedRowProperties
        get() = TXGeneratedRowProperties(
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

    val columnProperties: TXGeneratedColumnProperties
        get() = TXGeneratedColumnProperties(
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

    val textProperties: TXGeneratedTextProperties
        get() = TXGeneratedTextProperties(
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

    val buttonProperties: TXGeneratedButtonProperties
        get() = TXGeneratedButtonProperties(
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

    val imageProperties: TXGeneratedImageProperties
        get() = TXGeneratedImageProperties(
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

    val cardProperties: TXGeneratedCardProperties
        get() = TXGeneratedCardProperties(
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

    val listProperties: TXGeneratedListProperties
        get() = TXGeneratedListProperties(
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

    val scrollProperties: TXGeneratedScrollProperties
        get() = TXGeneratedScrollProperties(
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

    val catalogBadgeProperties: TXGeneratedCatalogBadgeProperties
        get() = TXGeneratedCatalogBadgeProperties(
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

    val catalogContainerProperties: TXGeneratedCatalogContainerProperties
        get() = TXGeneratedCatalogContainerProperties(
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

    val checkBoxProperties: TXGeneratedCheckBoxProperties
        get() = TXGeneratedCheckBoxProperties(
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

    val textFieldProperties: TXGeneratedTextFieldProperties
        get() = TXGeneratedTextFieldProperties(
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

    val richTextProperties: TXGeneratedRichTextProperties
        get() = TXGeneratedRichTextProperties(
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

    fun apply(component: String, domain: String, name: String, value: Any?): TXGeneratedUpdate? = when ("$domain:$name") {
        "style:padding" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { padding = (value as? Number)?.toDouble() ?: 0.0; TXGeneratedUpdate.COMPONENT } else null
        "style:gap" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { gap = (value as? Number)?.toDouble() ?: 0.0; TXGeneratedUpdate.COMPONENT } else null
        "style:position" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { position = (value as? String) ?: "relative"; TXGeneratedUpdate.NONE } else null
        "style:top" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { top = parseOptionalNumber(value); TXGeneratedUpdate.NONE } else null
        "style:right" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { right = parseOptionalNumber(value); TXGeneratedUpdate.NONE } else null
        "style:bottom" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { bottom = parseOptionalNumber(value); TXGeneratedUpdate.NONE } else null
        "style:left" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { left = parseOptionalNumber(value); TXGeneratedUpdate.NONE } else null
        "style:display" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { display = (value as? String) ?: "flex"; TXGeneratedUpdate.APPEARANCE } else null
        "style:opacity" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { opacity = (value as? Number)?.toDouble() ?: 1.0; TXGeneratedUpdate.APPEARANCE } else null
        "style:overflow" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { overflow = (value as? String) ?: "hidden"; TXGeneratedUpdate.APPEARANCE } else null
        "style:backgroundColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { backgroundColor = (value as? String) ?: ""; TXGeneratedUpdate.APPEARANCE } else null
        "style:borderRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderRadius = parseCornerRadii(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderTopLeftRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderTopLeftRadius = parseCornerRadius(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderTopRightRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderTopRightRadius = parseCornerRadius(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderBottomRightRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderBottomRightRadius = parseCornerRadius(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderBottomLeftRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderBottomLeftRadius = parseCornerRadius(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderWidth = parseEdgeNumbers(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderTopWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderTopWidth = parseOptionalNumber(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderRightWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderRightWidth = parseOptionalNumber(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderBottomWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderBottomWidth = parseOptionalNumber(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderLeftWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderLeftWidth = parseOptionalNumber(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderColor = parseEdgeStrings(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderTopColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderTopColor = parseOptionalString(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderRightColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderRightColor = parseOptionalString(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderBottomColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderBottomColor = parseOptionalString(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderLeftColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderLeftColor = parseOptionalString(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderStyle = parseEdgeStrings(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderTopStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderTopStyle = parseOptionalString(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderRightStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderRightStyle = parseOptionalString(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderBottomStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderBottomStyle = parseOptionalString(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderLeftStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { borderLeftStyle = parseOptionalString(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:boxShadow" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer", "CheckBox", "TextField", "RichText")) { boxShadow = parseShadowLayers(value); TXGeneratedUpdate.APPEARANCE } else null
        "props:text" -> if (component in setOf("Text", "Button")) { text = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
        "style:fontSize" -> if (component in setOf("Text", "Button", "TextField", "RichText")) { fontSize = (value as? Number)?.toDouble() ?: 15.0; TXGeneratedUpdate.COMPONENT } else null
        "style:fontWeight" -> if (component in setOf("Text", "Button", "TextField", "RichText")) { fontWeight = (value as? Number)?.toInt() ?: 400; TXGeneratedUpdate.COMPONENT } else null
        "style:maxLines" -> if (component in setOf("Text", "Button", "RichText")) { maxLines = (value as? Number)?.toInt() ?: 0; TXGeneratedUpdate.COMPONENT } else null
        "style:textAlign" -> if (component in setOf("Text", "TextField", "RichText")) { textAlign = (value as? String) ?: "left"; TXGeneratedUpdate.COMPONENT } else null
        "style:lineHeight" -> if (component in setOf("Text", "RichText")) { lineHeight = (value as? Number)?.toDouble() ?: 0.0; TXGeneratedUpdate.COMPONENT } else null
        "style:letterSpacing" -> if (component in setOf("Text", "TextField", "RichText")) { letterSpacing = (value as? Number)?.toDouble() ?: 0.0; TXGeneratedUpdate.COMPONENT } else null
        "style:color" -> if (component in setOf("Text", "Button", "TextField", "RichText")) { color = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
        "props:disabled" -> if (component in setOf("Button", "CheckBox", "TextField")) { disabled = (value as? Boolean) ?: false; TXGeneratedUpdate.INTERACTION } else null
        "props:url" -> if (component in setOf("Image")) { url = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
        "props:placeholder" -> if (component in setOf("Image", "TextField")) { placeholder = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
        "props:description" -> if (component in setOf("Image", "CheckBox")) { description = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
        "props:fit" -> if (component in setOf("Image")) { fit = (value as? String) ?: "fill"; TXGeneratedUpdate.COMPONENT } else null
        "props:loadAction" -> if (component in setOf("Image")) { loadAction = (value as? String) ?: ""; TXGeneratedUpdate.NONE } else null
        "props:errorAction" -> if (component in setOf("Image")) { errorAction = (value as? String) ?: ""; TXGeneratedUpdate.NONE } else null
        "props:scrollBarEnable" -> if (component in setOf("List", "Scroll")) { scrollBarEnable = (value as? Boolean) ?: true; TXGeneratedUpdate.COMPONENT } else null
        "props:orientation" -> if (component in setOf("List", "Scroll")) { orientation = (value as? String) ?: "vertical"; TXGeneratedUpdate.COMPONENT } else null
        "props:label" -> if (component in setOf("CatalogBadge")) { label = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
        "props:checked" -> if (component in setOf("CheckBox")) { checked = (value as? Boolean) ?: false; TXGeneratedUpdate.COMPONENT } else null
        "props:indeterminate" -> if (component in setOf("CheckBox")) { indeterminate = (value as? Boolean) ?: false; TXGeneratedUpdate.COMPONENT } else null
        "props:shape" -> if (component in setOf("CheckBox")) { shape = (value as? String) ?: "circle"; TXGeneratedUpdate.COMPONENT } else null
        "props:changeAction" -> if (component in setOf("CheckBox")) { changeAction = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
        "style:checkedColor" -> if (component in setOf("CheckBox")) { checkedColor = (value as? String) ?: "#3077F1"; TXGeneratedUpdate.COMPONENT } else null
        "style:uncheckedBorderColor" -> if (component in setOf("CheckBox")) { uncheckedBorderColor = (value as? String) ?: "#CCCCCC"; TXGeneratedUpdate.COMPONENT } else null
        "style:checkmarkColor" -> if (component in setOf("CheckBox")) { checkmarkColor = (value as? String) ?: "#FFFFFF"; TXGeneratedUpdate.COMPONENT } else null
        "style:disabledFillColor" -> if (component in setOf("CheckBox")) { disabledFillColor = (value as? String) ?: "#F2F2F2"; TXGeneratedUpdate.COMPONENT } else null
        "props:value" -> if (component in setOf("TextField")) { this.value = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
        "props:readOnly" -> if (component in setOf("TextField")) { readOnly = (value as? Boolean) ?: false; TXGeneratedUpdate.COMPONENT } else null
        "props:inputAction" -> if (component in setOf("TextField")) { inputAction = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
        "props:spans" -> if (component in setOf("RichText")) { spans = parseRichSpans(value); TXGeneratedUpdate.COMPONENT } else null
        else -> null
    }
}

internal object TXGeneratedCatalogManifest {
    fun value(name: String): String? = when (name) {
        "CatalogBadge" -> "{\"name\":\"CatalogBadge\",\"props\":{\"label\":\"string\"},\"children\":false}"
        "CatalogContainer" -> "{\"name\":\"CatalogContainer\",\"props\":{},\"children\":true}"
        else -> null
    }
}

sealed interface TXCatalogProps

internal fun txCatalogProps(name: String, source: TXGeneratedNodeProperties): TXCatalogProps? = when (name) {
    "CatalogBadge" -> TXCatalogBadgeProps(label = source.label)
    "CatalogContainer" -> TXCatalogContainerProps()
    else -> null
}
