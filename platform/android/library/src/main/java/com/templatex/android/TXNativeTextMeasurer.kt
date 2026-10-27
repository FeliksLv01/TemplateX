package com.templatex.android

import android.content.Context
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.text.LineBreaker
import android.os.Build
import android.text.Layout
import android.text.StaticLayout
import android.text.TextPaint
import android.text.TextUtils
import org.json.JSONObject
import kotlin.math.ceil
import kotlin.math.floor
import kotlin.math.max

class TXNativeTextMeasurer(context: Context) {
    private val density = context.resources.displayMetrics.density
    internal fun layout(spec: TXTextSpec, width: Float, undefined: Boolean = false): StaticLayout {
        val paint = TextPaint(TextPaint.ANTI_ALIAS_FLAG).apply {
            textSize = spec.fontSize.toFloat() * this@TXNativeTextMeasurer.density
            val weight = spec.fontWeight
            typeface = if (Build.VERSION.SDK_INT >= 28) Typeface.create(Typeface.DEFAULT, weight, false)
                       else Typeface.create("sans-serif", if (weight >= 600) Typeface.BOLD else Typeface.NORMAL)
            color = spec.color.takeIf { it.isNotEmpty() }?.let(::txColor) ?: Color.BLACK
            letterSpacing = spec.letterSpacing.toFloat() / spec.fontSize.toFloat()
        }
        val text = spec.text
        val pixels = if (undefined) ceil(Layout.getDesiredWidth(text, paint)).toInt()
                     else floor(max(0f, width) * density).toInt()
        val maxLines = spec.maxLines
        return StaticLayout.Builder.obtain(text, 0, text.length, paint, max(1, pixels))
            .setIncludePad(false)
            .setAlignment(when (spec.textAlign) {
                "center" -> Layout.Alignment.ALIGN_CENTER
                "right" -> Layout.Alignment.ALIGN_OPPOSITE
                else -> Layout.Alignment.ALIGN_NORMAL
            })
            .setLineSpacing(if (spec.lineHeight > 0)
                spec.lineHeight.toFloat() * density - paint.fontSpacing else 0f, 1f)
            .setBreakStrategy(LineBreaker.BREAK_STRATEGY_SIMPLE)
            .setHyphenationFrequency(Layout.HYPHENATION_FREQUENCY_NONE)
            .setMaxLines(if (maxLines == 0) Int.MAX_VALUE else maxLines)
            .apply { if (maxLines > 0) setEllipsize(TextUtils.TruncateAt.END) }
            .build()
    }

    // Called on the layout runner. Each call owns its paint and StaticLayout.
    @Suppress("UNUSED_PARAMETER")
    fun measure(json: ByteArray, width: Float, widthMode: Int, height: Float, heightMode: Int): FloatArray {
        val spec = TXTextSpec.from(JSONObject(json.toString(Charsets.UTF_8)))
        if (spec.text.isEmpty()) return floatArrayOf(0f, 0f)
        val layout = layout(spec, width, widthMode == 0)
        val measuredWidth = (0 until layout.lineCount).maxOfOrNull { layout.getLineWidth(it) } ?: 0f
        return floatArrayOf(ceil(measuredWidth) / density, layout.height / density)
    }
}
