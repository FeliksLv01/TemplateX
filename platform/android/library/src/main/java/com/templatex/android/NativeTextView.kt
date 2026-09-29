package com.templatex.android

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Typeface
import android.os.Build
import android.text.Layout
import android.text.StaticLayout
import android.text.TextPaint
import android.text.TextUtils
import android.view.View
import org.json.JSONObject
import kotlin.math.ceil
import kotlin.math.floor
import kotlin.math.max

class NativeTextMeasurer(context: Context) {
    private val density = context.resources.displayMetrics.density
    private val scaledDensity = context.resources.displayMetrics.scaledDensity
    fun layout(spec: JSONObject, width: Float, undefined: Boolean = false): StaticLayout {
        val paint = TextPaint(TextPaint.ANTI_ALIAS_FLAG).apply {
            textSize = spec.getDouble("fontSize").toFloat() * scaledDensity
            val weight = spec.getInt("fontWeight")
            typeface = if (Build.VERSION.SDK_INT >= 28) Typeface.create(Typeface.DEFAULT, weight, false)
                       else Typeface.create("sans-serif", if (weight >= 600) Typeface.BOLD else Typeface.NORMAL)
            color = spec.optString("color", "").takeIf { it.isNotEmpty() }?.let(Color::parseColor) ?: 0xff173b36.toInt()
            letterSpacing = spec.optDouble("letterSpacing", 0.0).toFloat() / spec.getDouble("fontSize").toFloat()
        }
        val text = spec.getString("text")
        val pixels = if (undefined) ceil(Layout.getDesiredWidth(text, paint)).toInt()
                     else floor(max(0f, width) * density).toInt()
        val maxLines = spec.getInt("maxLines")
        return StaticLayout.Builder.obtain(text, 0, text.length, paint, max(1, pixels))
            .setIncludePad(false)
            .setAlignment(when (spec.optString("textAlign", "left")) {
                "center" -> Layout.Alignment.ALIGN_CENTER
                "right" -> Layout.Alignment.ALIGN_OPPOSITE
                else -> Layout.Alignment.ALIGN_NORMAL
            })
            .setLineSpacing(if (spec.optDouble("lineHeight", 0.0) > 0)
                spec.getDouble("lineHeight").toFloat() * density - paint.fontSpacing else 0f, 1f)
            .setBreakStrategy(Layout.BREAK_STRATEGY_SIMPLE)
            .setHyphenationFrequency(Layout.HYPHENATION_FREQUENCY_NONE)
            .setMaxLines(if (maxLines == 0) Int.MAX_VALUE else maxLines)
            .apply { if (maxLines > 0) setEllipsize(TextUtils.TruncateAt.END) }
            .build()
    }

    // Called on the layout runner. Each call owns its paint and StaticLayout.
    @Suppress("UNUSED_PARAMETER")
    fun measure(json: ByteArray, width: Float, widthMode: Int, height: Float, heightMode: Int): FloatArray {
        val spec = JSONObject(json.toString(Charsets.UTF_8))
        if (spec.getString("text").isEmpty()) return floatArrayOf(0f, 0f)
        val layout = layout(spec, width, widthMode == 0)
        val measuredWidth = (0 until layout.lineCount).maxOfOrNull { layout.getLineWidth(it) } ?: 0f
        return floatArrayOf(ceil(measuredWidth) / density, layout.height / density)
    }
}

class NativeTextView(context: Context, private val measurer: NativeTextMeasurer) : View(context) {
    private var textLayout: StaticLayout? = null
    private var inset = 0f
    fun configure(node: JSONObject) {
        inset = node.getDouble("padding").toFloat() * resources.displayMetrics.density
        textLayout = measurer.layout(node, (node.getDouble("width") - 2 * node.getDouble("padding")).toFloat())
        contentDescription = node.getString("text")
        importantForAccessibility = IMPORTANT_FOR_ACCESSIBILITY_YES
        invalidate()
    }
    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        val save = canvas.save()
        canvas.clipRect(0, 0, width, height)
        canvas.translate(inset, inset)
        textLayout?.draw(canvas)
        canvas.restoreToCount(save)
    }
}
