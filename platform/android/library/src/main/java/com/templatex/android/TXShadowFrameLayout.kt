package com.templatex.android

import android.content.Context
import android.graphics.Canvas
import android.graphics.Rect
import android.view.View
import android.widget.FrameLayout
import kotlin.math.abs
import kotlin.math.ceil
import kotlin.math.max

class TXShadowFrameLayout(context: Context) : FrameLayout(context) {
    private val density = resources.displayMetrics.density
    private var shadowViews = mutableListOf<View>()
    private var insetSize = 0

    init { clipChildren = false; clipToPadding = false; setWillNotDraw(false) }

    fun setContent(view: View) {
        addView(view, LayoutParams(LayoutParams.MATCH_PARENT, LayoutParams.MATCH_PARENT))
    }

    fun configure(style: TXGeneratedNodeProperties, border: TXBorderDrawable) {
        shadowViews.forEach(::removeView)
        shadowViews.clear()
        val shadows = style.boxShadow ?: return
        val specs = shadows.map { layer ->
            val spec = TXShadowDrawer.ShadowData().apply {
                offsetX = layer.x.toFloat() * density
                offsetY = layer.y.toFloat() * density
                blurRadius = layer.blur.toFloat() * density
                blurRenderRadiusExtent = blurRadius * 1.25f
                spreadRadius = layer.spread.toFloat() * density
                inset = layer.inset
                color = txColor(layer.color)
            }
            spec
        }
        insetSize = ceil(specs.maxOfOrNull {
            max(abs(it.offsetX), abs(it.offsetY)) + it.blurRenderRadiusExtent + abs(it.spreadRadius)
        } ?: 0f).toInt() + 4
        specs.asReversed().forEach { spec ->
            val shadow = object : View(context) {
                private val drawer = TXShadowDrawer()
                override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) {
                    super.onSizeChanged(w, h, oldw, oldh)
                    if (w > 2 * insetSize && h > 2 * insetSize) {
                        drawer.updateShadow(spec,
                            Rect(insetSize, insetSize, w - insetSize, h - insetSize),
                            border.radii((w - 2 * insetSize).toFloat(), (h - 2 * insetSize).toFloat()))
                    }
                }
                override fun onDraw(canvas: Canvas) { drawer.draw(canvas) }
            }
            shadow.isClickable = false
            shadow.isFocusable = false
            val index = if (spec.inset) childCount else 0
            addView(shadow, index, LayoutParams(LayoutParams.MATCH_PARENT, LayoutParams.MATCH_PARENT))
            shadowViews.add(shadow)
        }
        requestLayout()
    }

    override fun onLayout(changed: Boolean, left: Int, top: Int, right: Int, bottom: Int) {
        super.onLayout(changed, left, top, right, bottom)
        shadowViews.forEach { it.layout(-insetSize, -insetSize, width + insetSize, height + insetSize) }
    }
}
