package com.templatex.android

enum class TXGeneratedUpdate { NONE, COMPONENT, APPEARANCE, INTERACTION, COMPONENT_AND_APPEARANCE }

data class TXGeneratedViewProperties(
    val padding: Double,
    val gap: Double,
    val overflow: String,
    val backgroundColor: String,
    val borderRadius: List<TXCornerRadius>?,
    val borderTopLeftRadius: TXCornerRadius?,
    val borderTopRightRadius: TXCornerRadius?,
    val borderBottomRightRadius: TXCornerRadius?,
    val borderBottomLeftRadius: TXCornerRadius?,
    val borderWidth: List<Double>?,
    val borderTopWidth: Double?,
    val borderRightWidth: Double?,
    val borderBottomWidth: Double?,
    val borderLeftWidth: Double?,
    val borderColor: List<String>?,
    val borderTopColor: String?,
    val borderRightColor: String?,
    val borderBottomColor: String?,
    val borderLeftColor: String?,
    val borderStyle: List<String>?,
    val borderTopStyle: String?,
    val borderRightStyle: String?,
    val borderBottomStyle: String?,
    val borderLeftStyle: String?,
    val boxShadow: List<TXShadowLayer>?
)

data class TXGeneratedRowProperties(
    val padding: Double,
    val gap: Double,
    val overflow: String,
    val backgroundColor: String,
    val borderRadius: List<TXCornerRadius>?,
    val borderTopLeftRadius: TXCornerRadius?,
    val borderTopRightRadius: TXCornerRadius?,
    val borderBottomRightRadius: TXCornerRadius?,
    val borderBottomLeftRadius: TXCornerRadius?,
    val borderWidth: List<Double>?,
    val borderTopWidth: Double?,
    val borderRightWidth: Double?,
    val borderBottomWidth: Double?,
    val borderLeftWidth: Double?,
    val borderColor: List<String>?,
    val borderTopColor: String?,
    val borderRightColor: String?,
    val borderBottomColor: String?,
    val borderLeftColor: String?,
    val borderStyle: List<String>?,
    val borderTopStyle: String?,
    val borderRightStyle: String?,
    val borderBottomStyle: String?,
    val borderLeftStyle: String?,
    val boxShadow: List<TXShadowLayer>?
)

data class TXGeneratedColumnProperties(
    val padding: Double,
    val gap: Double,
    val overflow: String,
    val backgroundColor: String,
    val borderRadius: List<TXCornerRadius>?,
    val borderTopLeftRadius: TXCornerRadius?,
    val borderTopRightRadius: TXCornerRadius?,
    val borderBottomRightRadius: TXCornerRadius?,
    val borderBottomLeftRadius: TXCornerRadius?,
    val borderWidth: List<Double>?,
    val borderTopWidth: Double?,
    val borderRightWidth: Double?,
    val borderBottomWidth: Double?,
    val borderLeftWidth: Double?,
    val borderColor: List<String>?,
    val borderTopColor: String?,
    val borderRightColor: String?,
    val borderBottomColor: String?,
    val borderLeftColor: String?,
    val borderStyle: List<String>?,
    val borderTopStyle: String?,
    val borderRightStyle: String?,
    val borderBottomStyle: String?,
    val borderLeftStyle: String?,
    val boxShadow: List<TXShadowLayer>?
)

data class TXGeneratedTextProperties(
    val padding: Double,
    val gap: Double,
    val overflow: String,
    val backgroundColor: String,
    val borderRadius: List<TXCornerRadius>?,
    val borderTopLeftRadius: TXCornerRadius?,
    val borderTopRightRadius: TXCornerRadius?,
    val borderBottomRightRadius: TXCornerRadius?,
    val borderBottomLeftRadius: TXCornerRadius?,
    val borderWidth: List<Double>?,
    val borderTopWidth: Double?,
    val borderRightWidth: Double?,
    val borderBottomWidth: Double?,
    val borderLeftWidth: Double?,
    val borderColor: List<String>?,
    val borderTopColor: String?,
    val borderRightColor: String?,
    val borderBottomColor: String?,
    val borderLeftColor: String?,
    val borderStyle: List<String>?,
    val borderTopStyle: String?,
    val borderRightStyle: String?,
    val borderBottomStyle: String?,
    val borderLeftStyle: String?,
    val boxShadow: List<TXShadowLayer>?,
    val text: String,
    val fontSize: Double,
    val fontWeight: Int,
    val maxLines: Int,
    val textAlign: String,
    val lineHeight: Double,
    val letterSpacing: Double,
    val color: String
)

data class TXGeneratedButtonProperties(
    val padding: Double,
    val gap: Double,
    val overflow: String,
    val backgroundColor: String,
    val borderRadius: List<TXCornerRadius>?,
    val borderTopLeftRadius: TXCornerRadius?,
    val borderTopRightRadius: TXCornerRadius?,
    val borderBottomRightRadius: TXCornerRadius?,
    val borderBottomLeftRadius: TXCornerRadius?,
    val borderWidth: List<Double>?,
    val borderTopWidth: Double?,
    val borderRightWidth: Double?,
    val borderBottomWidth: Double?,
    val borderLeftWidth: Double?,
    val borderColor: List<String>?,
    val borderTopColor: String?,
    val borderRightColor: String?,
    val borderBottomColor: String?,
    val borderLeftColor: String?,
    val borderStyle: List<String>?,
    val borderTopStyle: String?,
    val borderRightStyle: String?,
    val borderBottomStyle: String?,
    val borderLeftStyle: String?,
    val boxShadow: List<TXShadowLayer>?,
    val text: String,
    val fontSize: Double,
    val fontWeight: Int,
    val maxLines: Int,
    val disabled: Boolean
)

data class TXGeneratedImageProperties(
    val padding: Double,
    val gap: Double,
    val overflow: String,
    val backgroundColor: String,
    val borderRadius: List<TXCornerRadius>?,
    val borderTopLeftRadius: TXCornerRadius?,
    val borderTopRightRadius: TXCornerRadius?,
    val borderBottomRightRadius: TXCornerRadius?,
    val borderBottomLeftRadius: TXCornerRadius?,
    val borderWidth: List<Double>?,
    val borderTopWidth: Double?,
    val borderRightWidth: Double?,
    val borderBottomWidth: Double?,
    val borderLeftWidth: Double?,
    val borderColor: List<String>?,
    val borderTopColor: String?,
    val borderRightColor: String?,
    val borderBottomColor: String?,
    val borderLeftColor: String?,
    val borderStyle: List<String>?,
    val borderTopStyle: String?,
    val borderRightStyle: String?,
    val borderBottomStyle: String?,
    val borderLeftStyle: String?,
    val boxShadow: List<TXShadowLayer>?,
    val url: String,
    val placeholder: String,
    val description: String,
    val fit: String,
    val loadAction: String,
    val errorAction: String
)

data class TXGeneratedCardProperties(
    val padding: Double,
    val gap: Double,
    val overflow: String,
    val backgroundColor: String,
    val borderRadius: List<TXCornerRadius>?,
    val borderTopLeftRadius: TXCornerRadius?,
    val borderTopRightRadius: TXCornerRadius?,
    val borderBottomRightRadius: TXCornerRadius?,
    val borderBottomLeftRadius: TXCornerRadius?,
    val borderWidth: List<Double>?,
    val borderTopWidth: Double?,
    val borderRightWidth: Double?,
    val borderBottomWidth: Double?,
    val borderLeftWidth: Double?,
    val borderColor: List<String>?,
    val borderTopColor: String?,
    val borderRightColor: String?,
    val borderBottomColor: String?,
    val borderLeftColor: String?,
    val borderStyle: List<String>?,
    val borderTopStyle: String?,
    val borderRightStyle: String?,
    val borderBottomStyle: String?,
    val borderLeftStyle: String?,
    val boxShadow: List<TXShadowLayer>?
)

data class TXGeneratedListProperties(
    val padding: Double,
    val gap: Double,
    val overflow: String,
    val backgroundColor: String,
    val borderRadius: List<TXCornerRadius>?,
    val borderTopLeftRadius: TXCornerRadius?,
    val borderTopRightRadius: TXCornerRadius?,
    val borderBottomRightRadius: TXCornerRadius?,
    val borderBottomLeftRadius: TXCornerRadius?,
    val borderWidth: List<Double>?,
    val borderTopWidth: Double?,
    val borderRightWidth: Double?,
    val borderBottomWidth: Double?,
    val borderLeftWidth: Double?,
    val borderColor: List<String>?,
    val borderTopColor: String?,
    val borderRightColor: String?,
    val borderBottomColor: String?,
    val borderLeftColor: String?,
    val borderStyle: List<String>?,
    val borderTopStyle: String?,
    val borderRightStyle: String?,
    val borderBottomStyle: String?,
    val borderLeftStyle: String?,
    val boxShadow: List<TXShadowLayer>?,
    val orientation: String
)

data class TXGeneratedScrollProperties(
    val padding: Double,
    val gap: Double,
    val overflow: String,
    val backgroundColor: String,
    val borderRadius: List<TXCornerRadius>?,
    val borderTopLeftRadius: TXCornerRadius?,
    val borderTopRightRadius: TXCornerRadius?,
    val borderBottomRightRadius: TXCornerRadius?,
    val borderBottomLeftRadius: TXCornerRadius?,
    val borderWidth: List<Double>?,
    val borderTopWidth: Double?,
    val borderRightWidth: Double?,
    val borderBottomWidth: Double?,
    val borderLeftWidth: Double?,
    val borderColor: List<String>?,
    val borderTopColor: String?,
    val borderRightColor: String?,
    val borderBottomColor: String?,
    val borderLeftColor: String?,
    val borderStyle: List<String>?,
    val borderTopStyle: String?,
    val borderRightStyle: String?,
    val borderBottomStyle: String?,
    val borderLeftStyle: String?,
    val boxShadow: List<TXShadowLayer>?,
    val orientation: String
)

data class TXGeneratedCatalogBadgeProperties(
    val padding: Double,
    val gap: Double,
    val overflow: String,
    val backgroundColor: String,
    val borderRadius: List<TXCornerRadius>?,
    val borderTopLeftRadius: TXCornerRadius?,
    val borderTopRightRadius: TXCornerRadius?,
    val borderBottomRightRadius: TXCornerRadius?,
    val borderBottomLeftRadius: TXCornerRadius?,
    val borderWidth: List<Double>?,
    val borderTopWidth: Double?,
    val borderRightWidth: Double?,
    val borderBottomWidth: Double?,
    val borderLeftWidth: Double?,
    val borderColor: List<String>?,
    val borderTopColor: String?,
    val borderRightColor: String?,
    val borderBottomColor: String?,
    val borderLeftColor: String?,
    val borderStyle: List<String>?,
    val borderTopStyle: String?,
    val borderRightStyle: String?,
    val borderBottomStyle: String?,
    val borderLeftStyle: String?,
    val boxShadow: List<TXShadowLayer>?,
    val label: String
)

data class TXGeneratedCatalogContainerProperties(
    val padding: Double,
    val gap: Double,
    val overflow: String,
    val backgroundColor: String,
    val borderRadius: List<TXCornerRadius>?,
    val borderTopLeftRadius: TXCornerRadius?,
    val borderTopRightRadius: TXCornerRadius?,
    val borderBottomRightRadius: TXCornerRadius?,
    val borderBottomLeftRadius: TXCornerRadius?,
    val borderWidth: List<Double>?,
    val borderTopWidth: Double?,
    val borderRightWidth: Double?,
    val borderBottomWidth: Double?,
    val borderLeftWidth: Double?,
    val borderColor: List<String>?,
    val borderTopColor: String?,
    val borderRightColor: String?,
    val borderBottomColor: String?,
    val borderLeftColor: String?,
    val borderStyle: List<String>?,
    val borderTopStyle: String?,
    val borderRightStyle: String?,
    val borderBottomStyle: String?,
    val borderLeftStyle: String?,
    val boxShadow: List<TXShadowLayer>?
)

class TXGeneratedNodeProperties {
    var padding: Double = 0.0
        private set
    var gap: Double = 0.0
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
    var orientation: String = "vertical"
        private set
    var label: String = ""
        private set

    val viewProperties: TXGeneratedViewProperties
        get() = TXGeneratedViewProperties(
            padding = padding,
            gap = gap,
            overflow = overflow,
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
            padding = padding,
            gap = gap,
            overflow = overflow,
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
            boxShadow = boxShadow,
            text = text,
            fontSize = fontSize,
            fontWeight = fontWeight,
            maxLines = maxLines,
            textAlign = textAlign,
            lineHeight = lineHeight,
            letterSpacing = letterSpacing,
            color = color
        )

    val buttonProperties: TXGeneratedButtonProperties
        get() = TXGeneratedButtonProperties(
            padding = padding,
            gap = gap,
            overflow = overflow,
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
            boxShadow = boxShadow,
            text = text,
            fontSize = fontSize,
            fontWeight = fontWeight,
            maxLines = maxLines,
            disabled = disabled
        )

    val imageProperties: TXGeneratedImageProperties
        get() = TXGeneratedImageProperties(
            padding = padding,
            gap = gap,
            overflow = overflow,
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
            boxShadow = boxShadow,
            url = url,
            placeholder = placeholder,
            description = description,
            fit = fit,
            loadAction = loadAction,
            errorAction = errorAction
        )

    val cardProperties: TXGeneratedCardProperties
        get() = TXGeneratedCardProperties(
            padding = padding,
            gap = gap,
            overflow = overflow,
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
            padding = padding,
            gap = gap,
            overflow = overflow,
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
            boxShadow = boxShadow,
            orientation = orientation
        )

    val scrollProperties: TXGeneratedScrollProperties
        get() = TXGeneratedScrollProperties(
            padding = padding,
            gap = gap,
            overflow = overflow,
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
            boxShadow = boxShadow,
            orientation = orientation
        )

    val catalogBadgeProperties: TXGeneratedCatalogBadgeProperties
        get() = TXGeneratedCatalogBadgeProperties(
            padding = padding,
            gap = gap,
            overflow = overflow,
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
            boxShadow = boxShadow,
            label = label
        )

    val catalogContainerProperties: TXGeneratedCatalogContainerProperties
        get() = TXGeneratedCatalogContainerProperties(
            padding = padding,
            gap = gap,
            overflow = overflow,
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
        "style:padding" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { padding = (value as? Number)?.toDouble() ?: 0.0; TXGeneratedUpdate.COMPONENT } else null
        "style:gap" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { gap = (value as? Number)?.toDouble() ?: 0.0; TXGeneratedUpdate.COMPONENT } else null
        "style:overflow" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { overflow = (value as? String) ?: "hidden"; TXGeneratedUpdate.APPEARANCE } else null
        "style:backgroundColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { backgroundColor = (value as? String) ?: ""; TXGeneratedUpdate.APPEARANCE } else null
        "style:borderRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderRadius = parseCornerRadii(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderTopLeftRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderTopLeftRadius = parseCornerRadius(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderTopRightRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderTopRightRadius = parseCornerRadius(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderBottomRightRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderBottomRightRadius = parseCornerRadius(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderBottomLeftRadius" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderBottomLeftRadius = parseCornerRadius(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderWidth = parseEdgeNumbers(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderTopWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderTopWidth = parseOptionalNumber(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderRightWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderRightWidth = parseOptionalNumber(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderBottomWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderBottomWidth = parseOptionalNumber(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderLeftWidth" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderLeftWidth = parseOptionalNumber(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderColor = parseEdgeStrings(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderTopColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderTopColor = parseOptionalString(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderRightColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderRightColor = parseOptionalString(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderBottomColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderBottomColor = parseOptionalString(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderLeftColor" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderLeftColor = parseOptionalString(value); TXGeneratedUpdate.APPEARANCE } else null
        "style:borderStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderStyle = parseEdgeStrings(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderTopStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderTopStyle = parseOptionalString(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderRightStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderRightStyle = parseOptionalString(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderBottomStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderBottomStyle = parseOptionalString(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:borderLeftStyle" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { borderLeftStyle = parseOptionalString(value); TXGeneratedUpdate.COMPONENT_AND_APPEARANCE } else null
        "style:boxShadow" -> if (component in setOf("View", "Row", "Column", "Text", "Button", "Image", "Card", "List", "Scroll", "CatalogBadge", "CatalogContainer")) { boxShadow = parseShadowLayers(value); TXGeneratedUpdate.APPEARANCE } else null
        "props:text" -> if (component in setOf("Text", "Button")) { text = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
        "style:fontSize" -> if (component in setOf("Text", "Button")) { fontSize = (value as? Number)?.toDouble() ?: 15.0; TXGeneratedUpdate.COMPONENT } else null
        "style:fontWeight" -> if (component in setOf("Text", "Button")) { fontWeight = (value as? Number)?.toInt() ?: 400; TXGeneratedUpdate.COMPONENT } else null
        "style:maxLines" -> if (component in setOf("Text", "Button")) { maxLines = (value as? Number)?.toInt() ?: 0; TXGeneratedUpdate.COMPONENT } else null
        "style:textAlign" -> if (component in setOf("Text")) { textAlign = (value as? String) ?: "left"; TXGeneratedUpdate.COMPONENT } else null
        "style:lineHeight" -> if (component in setOf("Text")) { lineHeight = (value as? Number)?.toDouble() ?: 0.0; TXGeneratedUpdate.COMPONENT } else null
        "style:letterSpacing" -> if (component in setOf("Text")) { letterSpacing = (value as? Number)?.toDouble() ?: 0.0; TXGeneratedUpdate.COMPONENT } else null
        "style:color" -> if (component in setOf("Text")) { color = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
        "props:disabled" -> if (component in setOf("Button")) { disabled = (value as? Boolean) ?: false; TXGeneratedUpdate.INTERACTION } else null
        "props:url" -> if (component in setOf("Image")) { url = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
        "props:placeholder" -> if (component in setOf("Image")) { placeholder = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
        "props:description" -> if (component in setOf("Image")) { description = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
        "props:fit" -> if (component in setOf("Image")) { fit = (value as? String) ?: "fill"; TXGeneratedUpdate.COMPONENT } else null
        "props:loadAction" -> if (component in setOf("Image")) { loadAction = (value as? String) ?: ""; TXGeneratedUpdate.NONE } else null
        "props:errorAction" -> if (component in setOf("Image")) { errorAction = (value as? String) ?: ""; TXGeneratedUpdate.NONE } else null
        "props:orientation" -> if (component in setOf("List", "Scroll")) { orientation = (value as? String) ?: "vertical"; TXGeneratedUpdate.COMPONENT } else null
        "props:label" -> if (component in setOf("CatalogBadge")) { label = (value as? String) ?: ""; TXGeneratedUpdate.COMPONENT } else null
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

data class TXCatalogBadgeProps(
    val label: String
) : TXCatalogProps

class TXCatalogContainerProps : TXCatalogProps

internal fun txCatalogProps(name: String, source: TXGeneratedNodeProperties): TXCatalogProps? = when (name) {
    "CatalogBadge" -> TXCatalogBadgeProps(label = source.label)
    "CatalogContainer" -> TXCatalogContainerProps()
    else -> null
}
