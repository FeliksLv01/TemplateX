package com.templatex.demo

import android.content.res.AssetManager
import com.templatex.android.TemplateThemeFont
import com.templatex.android.TemplateThemeTokenProvider
import com.templatex.android.TemplateThemeTokens
import org.json.JSONObject

object ExampleThemeTokenProvider : TemplateThemeTokenProvider {
    private var themes: JSONObject? = null
    var isDark = false
    var scale = 1f
    fun initialize(assets: AssetManager) {
        if (themes == null) themes = JSONObject(assets.open("example-theme.json").bufferedReader().use { it.readText() })
    }
    override fun snapshot(): TemplateThemeTokens {
        val base = checkNotNull(themes).getJSONObject(if (isDark) "dark" else "light")
        val colors = base.getJSONObject("color")
        val fonts = base.getJSONObject("font")
        return TemplateThemeTokens(
            colors.keys().asSequence().associateWith { colors.getString(it) },
            fonts.keys().asSequence().associateWith {
                val font = fonts.getJSONObject(it)
                TemplateThemeFont(font.getDouble("fontSize").toFloat() * scale, font.getInt("fontWeight"),
                    if (font.has("lineHeight")) font.getDouble("lineHeight").toFloat() * scale else null)
            }
        )
    }
}
