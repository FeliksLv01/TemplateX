package com.templatex.android

import android.graphics.Canvas
import android.graphics.Color
import android.graphics.ColorFilter
import android.graphics.DashPathEffect
import android.graphics.Paint
import android.graphics.Path
import android.graphics.PixelFormat
import android.graphics.RectF
import android.graphics.drawable.Drawable
import kotlin.math.max
import kotlin.math.min
import kotlin.math.abs
import kotlin.math.sqrt

internal fun txColor(hex: String): Int {
    if (hex.length == 9 && hex.startsWith('#')) return Color.parseColor("#${hex.substring(7)}${hex.substring(1,7)}")
    return Color.parseColor(hex)
}

internal enum class BorderStyle(val wireName: String) {
    SOLID("solid"), DASHED("dashed"), DOTTED("dotted"), DOUBLE("double"), GROOVE("groove"), RIDGE("ridge"), INSET("inset"), OUTSET("outset"), HIDDEN("hidden"), NONE("none");

    companion object {
        private val byName = entries.associateBy { it.wireName }
        fun decode(name: String) = byName[name] ?: SOLID
    }
}

class BorderDrawable(private val density: Float) : Drawable() {
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG)
    private var style = GeneratedNodeProperties()
    private var defaultRadius = 0f
    private var defaultBorder = false
    fun configure(style: GeneratedNodeProperties, defaultRadius: Float = 0f, defaultBorder: Boolean = false) {
        this.style = style
        this.defaultRadius = defaultRadius
        this.defaultBorder = defaultBorder
        invalidateSelf()
    }

    fun radii(width: Float, height: Float): FloatArray {
        val length = RadiusLength(defaultRadius.toDouble(), false)
        val fallback = CornerRadius(length, length)
        val values = style.borderRadius ?: List(4) { fallback }
        val overrides = listOf(style.borderTopLeftRadius, style.borderTopRightRadius,
            style.borderBottomRightRadius, style.borderBottomLeftRadius)
        val result = FloatArray(8)
        overrides.forEachIndexed { index, override ->
            val corner = override ?: values[index]
            result[index * 2] = corner.horizontal.resolve(width, density)
            result[index * 2 + 1] = corner.vertical.resolve(height, density)
        }
        var factor = 1f
        val limits = floatArrayOf(width, height, width, height)
        val sums = floatArrayOf(result[0] + result[2], result[3] + result[5],
            result[4] + result[6], result[1] + result[7])
        for (i in 0..3) if (sums[i] > 0) factor = min(factor, limits[i] / sums[i])
        if (factor < 1) for (i in result.indices) result[i] *= factor
        return result
    }

    fun widths(): FloatArray {
        val values = style.borderWidth ?: List(4) { if (defaultBorder) 1.0 else 0.0 }
        val overrides = listOf(style.borderTopWidth, style.borderRightWidth,
            style.borderBottomWidth, style.borderLeftWidth)
        val styles = styles()
        return FloatArray(4) { index ->
            if (styles[index] == BorderStyle.NONE || styles[index] == BorderStyle.HIDDEN) 0f
            else (overrides[index] ?: values[index]).toFloat() * density
        }
    }

    private fun styles(): Array<BorderStyle> {
        val values = style.decodedBorderStyle ?: List(4) { BorderStyle.SOLID }
        val overrides = listOf(style.decodedBorderTopStyle, style.decodedBorderRightStyle,
            style.decodedBorderBottomStyle, style.decodedBorderLeftStyle)
        return Array(4) { index -> overrides[index] ?: values[index] }
    }

    private fun colors(): IntArray {
        val values = style.borderColor ?: List(4) { if (defaultBorder) "#e1e9e3" else "#000000" }
        val overrides = listOf(style.borderTopColor, style.borderRightColor,
            style.borderBottomColor, style.borderLeftColor)
        return IntArray(4) { index -> txColor(overrides[index] ?: values[index]) }
    }

    private fun path(box: RectF, radius: FloatArray, widths: FloatArray, fraction: Float): Path {
        val rect = RectF(box.left + widths[3] * fraction, box.top + widths[0] * fraction,
            box.right - widths[1] * fraction, box.bottom - widths[2] * fraction)
        val r = floatArrayOf(max(0f,radius[0]-widths[3]*fraction), max(0f,radius[1]-widths[0]*fraction),
            max(0f,radius[2]-widths[1]*fraction), max(0f,radius[3]-widths[0]*fraction),
            max(0f,radius[4]-widths[1]*fraction), max(0f,radius[5]-widths[2]*fraction),
            max(0f,radius[6]-widths[3]*fraction), max(0f,radius[7]-widths[2]*fraction))
        return Path().apply { addRoundRect(rect, r, Path.Direction.CW) }
    }

    fun clipPath(width: Float, height: Float): Path =
        path(RectF(0f, 0f, width, height), radii(width, height), FloatArray(4), 0f)

    fun contentClipPath(width: Float, height: Float): Path =
        path(RectF(0f, 0f, width, height), radii(width, height), widths(), 1f)

    private fun cornerIntersection(ellipse: RectF, startX: Float, startY: Float, endX: Float, endY: Float,
        positiveRoot: Boolean, fallbackX: Float, fallbackY: Float): FloatArray {
        val a = ellipse.width() / 2f
        val b = ellipse.height() / 2f
        val dx = endX - startX
        if (a <= 0f || b <= 0f || abs(dx) < 0.0001f) return floatArrayOf(fallbackX, fallbackY)
        val cx = ellipse.centerX()
        val cy = ellipse.centerY()
        val m = (endY - startY) / dx
        val c = startY - cy - m * (startX - cx)
        val aa = b * b + a * a * m * m
        val bb = 2f * a * a * c * m
        val discriminant = (a * a * (b * b - c * c)) / aa + (bb / (2f * aa)) * (bb / (2f * aa))
        if (discriminant < 0f) return floatArrayOf(fallbackX, fallbackY)
        val x = -bb / (2f * aa) + (if (positiveRoot) 1f else -1f) * sqrt(discriminant)
        val pointX = x + cx
        val pointY = m * x + c + cy
        return if (pointX.isFinite() && pointY.isFinite()) floatArrayOf(pointX, pointY)
               else floatArrayOf(fallbackX, fallbackY)
    }

    private fun sideRegions(width: Float, height: Float, radius: FloatArray, widths: FloatArray): Array<FloatArray> {
        val top = widths[0]; val right = widths[1]; val bottom = widths[2]; val left = widths[3]
        val inner = floatArrayOf(max(0f, radius[0]-left), max(0f, radius[1]-top),
            max(0f, radius[2]-right), max(0f, radius[3]-top),
            max(0f, radius[4]-right), max(0f, radius[5]-bottom),
            max(0f, radius[6]-left), max(0f, radius[7]-bottom))
        val tl = cornerIntersection(RectF(left,top,left+2*inner[0],top+2*inner[1]),
            0f,0f,left,top,false,left,top)
        val tr = cornerIntersection(RectF(width-right-2*inner[2],top,width-right,top+2*inner[3]),
            width,0f,width-right,top,true,width-right,top)
        val br = cornerIntersection(RectF(width-right-2*inner[4],height-bottom-2*inner[5],width-right,height-bottom),
            width,height,width-right,height-bottom,true,width-right,height-bottom)
        val bl = cornerIntersection(RectF(left,height-bottom-2*inner[7],left+2*inner[6],height-bottom),
            0f,height,left,height-bottom,false,left,height-bottom)
        return arrayOf(
            floatArrayOf(0f,0f,width,0f,tr[0],tr[1],tl[0],tl[1]),
            floatArrayOf(width,0f,width,height,br[0],br[1],tr[0],tr[1]),
            floatArrayOf(width,height,0f,height,bl[0],bl[1],br[0],br[1]),
            floatArrayOf(0f,height,0f,0f,tl[0],tl[1],bl[0],bl[1]))
    }

    override fun draw(canvas: Canvas) {
        val box = RectF(bounds)
        if (box.isEmpty) return
        val widths = widths()
        if (widths.all { it <= 0 }) return
        val radius = radii(box.width(), box.height())
        val colors = colors()
        val styles = styles()
        val ringSave = canvas.save()
        canvas.clipPath(path(box, radius, widths, 0f))
        val inner = path(box, radius, widths, 1f)
        if (android.os.Build.VERSION.SDK_INT >= 26) canvas.clipOutPath(inner)
        else {
            @Suppress("DEPRECATION")
            canvas.clipPath(inner, android.graphics.Region.Op.DIFFERENCE)
        }
        val w = box.width(); val h = box.height()
        val regions = sideRegions(w, h, radius, widths)
        for (side in 0..3) {
            if (widths[side] <= 0 || styles[side] == BorderStyle.NONE || styles[side] == BorderStyle.HIDDEN) continue
            val region = regions[side]
            val clip = Path().apply {
                moveTo(region[0],region[1]); lineTo(region[2],region[3]); lineTo(region[4],region[5]);
                lineTo(region[6],region[7]); close()
            }
            val saved = canvas.save()
            canvas.clipPath(clip)
            val color = colors[side]
            fun stroke(fraction: Float, lineWidth: Float, paintColor: Int, effect: DashPathEffect? = null) {
                paint.reset(); paint.isAntiAlias = true; paint.style = Paint.Style.STROKE
                paint.strokeWidth = lineWidth; paint.color = paintColor; paint.pathEffect = effect
                canvas.drawPath(path(box, radius, widths, fraction), paint)
                paint.pathEffect = null
            }
            when (styles[side]) {
                BorderStyle.DASHED, BorderStyle.DOTTED -> {
                    val line = widths[side]
                    if (radius.any { it > 0.001f }) {
                        val dash = if (styles[side] == BorderStyle.DOTTED) line else line * 3
                        stroke(0.5f, widths.maxOrNull() ?: line, color,
                            DashPathEffect(floatArrayOf(dash, dash, dash, dash), 0f))
                    } else {
                        val length = if (side % 2 == 0) box.width() else box.height()
                        val sectionLength = max(line, 1f) * (if (styles[side] == BorderStyle.DOTTED) 2f else 6f) * 0.5f
                        val count = ((length / sectionLength - 0.5f) * 0.5f).toInt() * 2 + 1
                        paint.reset(); paint.isAntiAlias = true; paint.style = Paint.Style.STROKE
                        paint.strokeWidth = line; paint.color = color
                        if (count > 1) {
                            val dash = length / count
                            paint.pathEffect = DashPathEffect(floatArrayOf(dash, dash), 0f)
                        }
                        when (side) {
                            0 -> canvas.drawLine(0f, line/2, box.width(), line/2, paint)
                            1 -> canvas.drawLine(box.width()-line/2, 0f, box.width()-line/2, box.height(), paint)
                            2 -> canvas.drawLine(box.width(), box.height()-line/2, 0f, box.height()-line/2, paint)
                            else -> canvas.drawLine(line/2, box.height(), line/2, 0f, paint)
                        }
                        paint.pathEffect = null
                    }
                }
                BorderStyle.DOUBLE -> {
                    stroke(1f/6f, widths[side]/3f, color)
                    stroke(5f/6f, widths[side]/3f, color)
                }
                BorderStyle.GROOVE, BorderStyle.RIDGE -> {
                    val dark = (color and 0x00fefefe).ushr(1) or (color and -0x1000000)
                    val outerDark = (side == 0 || side == 3) == (styles[side] == BorderStyle.GROOVE)
                    stroke(0.25f, widths[side]/2f, if (outerDark) dark else color)
                    stroke(0.75f, widths[side]/2f, if (outerDark) color else dark)
                }
                BorderStyle.INSET, BorderStyle.OUTSET -> {
                    val dark = (side == 0 || side == 3) == (styles[side] == BorderStyle.INSET)
                    stroke(0.5f, widths[side], if (dark) ((color and 0x00fefefe).ushr(1) or (color and -0x1000000)) else color)
                }
                else -> stroke(0.5f, widths[side], color)
            }
            canvas.restoreToCount(saved)
        }
        canvas.restoreToCount(ringSave)
    }

    override fun setAlpha(alpha: Int) { paint.alpha = alpha; invalidateSelf() }
    override fun setColorFilter(colorFilter: ColorFilter?) { paint.colorFilter = colorFilter; invalidateSelf() }
    @Deprecated("Deprecated in Java")
    override fun getOpacity() = PixelFormat.TRANSLUCENT
}
