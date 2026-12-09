package com.templatex.android

import android.os.Looper
import org.json.JSONObject

data class TemplateThemeFont(val fontSize: Float, val fontWeight: Int = 400, val lineHeight: Float? = null)
data class TemplateThemeTokens(val color: Map<String, String> = emptyMap(), val font: Map<String, TemplateThemeFont> = emptyMap()) {
    internal fun encode(): String {
        require(color.size <= 256 && font.size <= 256)
        val colors = JSONObject()
        color.forEach { (key, value) ->
            require(key.isNotEmpty() && key.length <= 64 && Regex("#[0-9a-fA-F]{6}([0-9a-fA-F]{2})?").matches(value))
            colors.put(key, value)
        }
        val fonts = JSONObject()
        font.forEach { (key, value) ->
            require(key.isNotEmpty() && key.length <= 64 && value.fontSize.isFinite() && value.fontSize in 1f..256f)
            require(value.fontWeight in 100..900 && value.fontWeight % 100 == 0)
            require(value.lineHeight == null || (value.lineHeight.isFinite() && value.lineHeight in 0f..512f))
            fonts.put(key, JSONObject().put("fontSize", value.fontSize).put("fontWeight", value.fontWeight).apply {
                value.lineHeight?.let { put("lineHeight", it) }
            })
        }
        return JSONObject().put("color", colors).put("font", fonts).toString()
    }
}
fun interface TemplateThemeTokenProvider { fun snapshot(): TemplateThemeTokens }

/** Process-wide host configuration. All access requires the main thread. */
object TemplateConfiguration {
    var themeTokenProvider: TemplateThemeTokenProvider? = null
        private set
    internal var themeJSON = TemplateThemeTokens().encode()
        private set
    private val observers = mutableMapOf<Any, (String) -> Unit>()
    fun configure(themeTokenProvider: TemplateThemeTokenProvider?) {
        check(Looper.myLooper() == Looper.getMainLooper())
        val next = (themeTokenProvider?.snapshot() ?: TemplateThemeTokens()).encode()
        this.themeTokenProvider = themeTokenProvider
        themeJSON = next
        observers.values.toList().forEach { it(next) }
    }
    fun refreshTheme() = configure(themeTokenProvider)
    internal fun observe(listener: (String) -> Unit): AutoCloseable {
        val key = Any()
        observers[key] = listener
        return AutoCloseable { observers.remove(key) }
    }
}
