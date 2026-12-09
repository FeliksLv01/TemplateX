package com.templatex.android

import org.json.JSONArray

data class RadiusLength(val value: Double, val percent: Boolean) {
    fun resolve(dimension: Float, density: Float): Float =
        if (percent) dimension * value.toFloat() / 100f else value.toFloat() * density
}

data class CornerRadius(val horizontal: RadiusLength, val vertical: RadiusLength)

data class ShadowLayer(
    val x: Double, val y: Double, val blur: Double, val spread: Double,
    val inset: Boolean, val color: String
)

private fun items(value: Any?): List<Any>? = when (value) {
    null, JSONObjectNull -> null
    is JSONArray -> (0 until value.length()).map { value.get(it) }
    else -> listOf(value)
}

private val JSONObjectNull = org.json.JSONObject.NULL

private fun <T> expand(values: List<T>?): List<T>? {
    if (values.isNullOrEmpty() || values.size > 4) return null
    return when (values.size) {
        1 -> List(4) { values[0] }
        2 -> listOf(values[0], values[1], values[0], values[1])
        3 -> listOf(values[0], values[1], values[2], values[1])
        else -> values
    }
}

private fun radiusLength(value: Any?): RadiusLength? = when (value) {
    is Number -> RadiusLength(value.toDouble(), false)
    is String -> if (value.endsWith('%')) value.dropLast(1).toDoubleOrNull()?.let { RadiusLength(it, true) } else null
    else -> null
}

internal fun parseCornerRadius(value: Any?): CornerRadius? {
    if (value is JSONArray && value.length() == 2) {
        val horizontal = radiusLength(value.opt(0)) ?: return null
        val vertical = radiusLength(value.opt(1)) ?: return null
        return CornerRadius(horizontal, vertical)
    }
    val length = radiusLength(value) ?: return null
    return CornerRadius(length, length)
}

internal fun parseCornerRadii(value: Any?): List<CornerRadius>? {
    val values = items(value) ?: return null
    val parsed = values.mapNotNull(::parseCornerRadius)
    return if (parsed.size == values.size) expand(parsed) else null
}

internal fun parseEdgeNumbers(value: Any?): List<Double>? {
    val values = items(value) ?: return null
    val parsed = values.mapNotNull { (it as? Number)?.toDouble() }
    return if (parsed.size == values.size) expand(parsed) else null
}

internal fun parseEdgeStrings(value: Any?): List<String>? {
    val values = items(value) ?: return null
    val parsed = values.mapNotNull { it as? String }
    return if (parsed.size == values.size) expand(parsed) else null
}

internal fun parseOptionalNumber(value: Any?): Double? = (value as? Number)?.toDouble()
internal fun parseOptionalString(value: Any?): String? = value as? String

internal fun parseShadowLayers(value: Any?): List<ShadowLayer>? {
    val values = items(value) ?: return null
    val parsed = values.mapNotNull { item ->
        val tuple = item as? JSONArray ?: return@mapNotNull null
        if (tuple.length() != 6) return@mapNotNull null
        val numbers = (0..4).map { tuple.opt(it) as? Number }
        val color = tuple.opt(5) as? String
        if (numbers.any { it == null } || color == null) return@mapNotNull null
        ShadowLayer(numbers[0]!!.toDouble(), numbers[1]!!.toDouble(), numbers[2]!!.toDouble(),
            numbers[3]!!.toDouble(), numbers[4]!!.toInt() == 1, color)
    }
    return if (parsed.size == values.size) parsed else null
}
