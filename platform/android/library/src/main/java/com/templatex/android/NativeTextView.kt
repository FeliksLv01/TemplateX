package com.templatex.android

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.text.LineBreaker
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

internal data class TXTextSpec(val text: String, val fontSize: Double, val fontWeight: Int, val maxLines: Int,
    val textAlign: String, val lineHeight: Double, val letterSpacing: Double, val color: String) {
    companion object {
        fun from(parameters: TXGeneratedTextProperties) = TXTextSpec(
            parameters.text, parameters.fontSize, parameters.fontWeight, parameters.maxLines,
            parameters.textAlign, parameters.lineHeight, parameters.letterSpacing, parameters.color)
        fun from(json: JSONObject) = TXTextSpec(json.getString("text"), json.getDouble("fontSize"),
            json.getInt("fontWeight"), json.getInt("maxLines"), json.optString("textAlign", "left"),
            json.optDouble("lineHeight", 0.0), json.optDouble("letterSpacing", 0.0), json.optString("color", ""))
    }
}

class NativeTextMeasurer(context: Context) {
    private val density = context.resources.displayMetrics.density
    private val scaledDensity = context.resources.displayMetrics.scaledDensity
    internal fun layout(spec: TXTextSpec, width: Float, undefined: Boolean = false): StaticLayout {
        val paint = TextPaint(TextPaint.ANTI_ALIAS_FLAG).apply {
            textSize = spec.fontSize.toFloat() * scaledDensity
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

class NativeTextView(context: Context, private val measurer: NativeTextMeasurer) : View(context) {
    internal var borderDrawable: TXBorderDrawable? = null
    internal var clipsContent = true
    private var textLayout: StaticLayout? = null
    private var insetX = 0f
    private var insetY = 0f
    internal fun configure(parameters: TXGeneratedTextProperties, width: Float, border: FloatArray) {
        val padding = parameters.padding.toFloat() * resources.displayMetrics.density
        updateText(TXTextSpec.from(parameters), width, padding, border)
    }

    fun configure(node: JSONObject) {
        val padding = node.getDouble("padding").toFloat() * resources.displayMetrics.density
        val border = borderDrawable?.widths() ?: FloatArray(4)
        updateText(TXTextSpec.from(node), node.getDouble("width").toFloat(), padding, border)
    }

    private fun updateText(spec: TXTextSpec, width: Float, padding: Float, border: FloatArray) {
        insetX = padding + border[3]
        insetY = padding + border[0]
        val availablePixels = width * resources.displayMetrics.density -
            2 * padding - border[1] - border[3]
        textLayout = measurer.layout(spec, availablePixels / resources.displayMetrics.density)
        contentDescription = spec.text
        importantForAccessibility = IMPORTANT_FOR_ACCESSIBILITY_YES
        invalidate()
    }
    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        val save = canvas.save()
        if (clipsContent) borderDrawable?.let { canvas.clipPath(it.clipPath(width.toFloat(), height.toFloat())) }
        canvas.translate(insetX, insetY)
        textLayout?.draw(canvas)
        canvas.restoreToCount(save)
    }
}
