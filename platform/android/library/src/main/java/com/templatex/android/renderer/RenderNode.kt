package com.templatex.android

import org.json.JSONObject
import org.json.JSONArray

internal data class ListItem(val id: String, val key: String, val type: String,
                               val estimatedHeight: Double, val estimatedWidth: Double)

internal object InternalProperty {
    const val VIRTUAL_LIST = "virtualList"
    const val LIST_ITEMS = "listItems"
    const val LONG_PRESS_ACTION = "longPressAction"
}

internal class RenderNode(val id: String, val type: String) {
    val componentType = ComponentType.fromWireName(type)
    val props = JSONObject()
    val style = JSONObject()
    var event = ""
    var longPressEvent = ""
    var parent: String? = null
    val children = mutableListOf<String>()
    var x = 0.0
    var y = 0.0
    var width = 0.0
    var height = 0.0
    val typed = GeneratedNodeProperties()
    var virtualList = false
    var listItems: List<ListItem> = emptyList()

    fun applyProperty(domain: RenderDomain, name: String, remove: Boolean, value: Any?): GeneratedUpdate? {
        val values = when (domain) {
            RenderDomain.PROPS -> props
            RenderDomain.STYLE -> style
        }
        if (remove) values.remove(name) else values.put(name, value)
        if (componentType == ComponentType.LIST && domain == RenderDomain.PROPS) {
            when (name) {
                InternalProperty.VIRTUAL_LIST -> virtualList = !remove && value == true
                InternalProperty.LIST_ITEMS -> listItems = (value as? JSONArray)?.let { rows ->
                    (0 until rows.length()).map { index ->
                        val row = rows.getJSONObject(index)
                        ListItem(row.getString("id"), row.getString("key"), row.getString("type"),
                            row.optDouble("estimatedHeight", 44.0), row.optDouble("estimatedWidth", 44.0))
                    }
                } ?: emptyList()
            }
        }
        return typed.apply(type, domain.wireName, name, if (remove) null else value)
    }

    fun componentInput(): JSONObject = JSONObject()
        .put("id", id).put("type", type).put("props", props).put("style", style)

    fun debugSnapshot(): JSONObject = JSONObject().apply {
        put("id", id); put("type", type)
        val copiedProps = JSONObject()
        for (key in props.keys()) copiedProps.put(key, props.get(key))
        put("props", copiedProps)
        for (key in props.keys()) put(key, props.get(key))
        put("text", props.optString("text", "")); put("disabled", typed.disabled)
        put("fontSize", style.optDouble("fontSize", 15.0)); put("fontWeight", style.optInt("fontWeight", 400))
        put("textAlign", style.optString("textAlign", "left")); put("lineHeight", style.optDouble("lineHeight", 0.0))
        put("letterSpacing", style.optDouble("letterSpacing", 0.0))
        put("color", style.optString("color", "")); put("backgroundColor", style.optString("backgroundColor", ""))
        put("maxLines", style.optInt("maxLines", 0)); put("padding", style.optDouble("padding", 0.0))
        put("action", event); put("x", x); put("y", y); put("width", width); put("height", height)
    }
}
