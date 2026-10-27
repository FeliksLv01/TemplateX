package com.templatex.demo

import android.content.res.AssetManager
import com.templatex.android.TXThemeFont
import com.templatex.android.TXThemeTokenProvider
import com.templatex.android.TXThemeTokens
import org.json.JSONObject

object ExampleThemeTokenProvider : TXThemeTokenProvider {
    private var themes: JSONObject? = null
    var isDark = false
    var scale = 1f
    fun initialize(assets: AssetManager) {
        if (themes == null) themes = JSONObject(assets.open("example-theme.json").bufferedReader().use { it.readText() })
    }
    override fun snapshot(): TXThemeTokens {
        val base = checkNotNull(themes).getJSONObject(if (isDark) "dark" else "light")
        val colors = base.getJSONObject("color")
        val fonts = base.getJSONObject("font")
        return TXThemeTokens(
            colors.keys().asSequence().associateWith { colors.getString(it) },
            fonts.keys().asSequence().associateWith {
                val font = fonts.getJSONObject(it)
                TXThemeFont(font.getDouble("fontSize").toFloat() * scale, font.getInt("fontWeight"),
                    if (font.has("lineHeight")) font.getDouble("lineHeight").toFloat() * scale else null)
            }
        )
    }
}
