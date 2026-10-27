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

class TXNativeTextView(context: Context, private val measurer: TXNativeTextMeasurer) : View(context) {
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
