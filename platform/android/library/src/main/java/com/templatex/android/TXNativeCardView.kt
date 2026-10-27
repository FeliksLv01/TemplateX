package com.templatex.android

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Rect
import android.graphics.drawable.GradientDrawable
import android.view.View
import android.widget.FrameLayout
import kotlin.math.roundToInt

class TXNativeCardView(context: Context) : FrameLayout(context) {
    var shadowEnabled = true
        set(value) { field = value; shadowView.visibility = if (value) View.VISIBLE else View.GONE }
    private val density = resources.displayMetrics.density
    private val shadowInset = (28 * density).roundToInt()
    private val shape = GradientDrawable().apply { setColor(Color.WHITE) }
    private val shadowView = object : View(context) {
        private val drawer = TXShadowDrawer()
        var radii = FloatArray(8) { 12 * density }
            set(value) { field = value; updateShadow() }

        private fun updateShadow() {
            if (width <= 2 * shadowInset || height <= 2 * shadowInset) return
            val shadow = TXShadowDrawer.ShadowData().apply {
                color = 0x14173b36
                offsetX = 0f
                offsetY = 3 * density
                blurRadius = 16 * density
                blurRenderRadiusExtent = blurRadius * 1.25f
                spreadRadius = 0f
            }
            drawer.updateShadow(shadow, Rect(shadowInset, shadowInset, width - shadowInset, height - shadowInset),
                radii)
            invalidate()
        }

        override fun onSizeChanged(width: Int, height: Int, oldWidth: Int, oldHeight: Int) {
            super.onSizeChanged(width, height, oldWidth, oldHeight)
            updateShadow()
        }

        override fun onDraw(canvas: Canvas) {
            drawer.draw(canvas)
        }
    }
    val contentView = TXClipFrameLayout(context).apply { background = shape }

    init {
        clipChildren = false
        clipToPadding = false
        addView(shadowView, LayoutParams(LayoutParams.MATCH_PARENT, LayoutParams.MATCH_PARENT))
        addView(contentView, LayoutParams(LayoutParams.MATCH_PARENT, LayoutParams.MATCH_PARENT))
        configure(12.0, true)
    }

    override fun onLayout(changed: Boolean, left: Int, top: Int, right: Int, bottom: Int) {
        super.onLayout(changed, left, top, right, bottom)
        shadowView.layout(-shadowInset, -shadowInset, width + shadowInset, height + shadowInset)
    }

    internal fun setContentColor(color: Int) {
        shape.setColor(color)
    }

    fun configure(radius: Double, clipsContent: Boolean) {
        val pixels = (radius * density).toFloat()
        val corners = FloatArray(8) { pixels }
        shape.cornerRadii = corners
        shadowView.radii = corners
        contentView.clipsContent = clipsContent
        contentView.clipChildren = false
        contentView.clipToPadding = false
        contentView.invalidate()
    }

    fun configure(border: TXBorderDrawable, clipsContent: Boolean) {
        val corners = border.radii(width.toFloat(), height.toFloat())
        shape.cornerRadii = corners
        shadowView.radii = corners
        contentView.borderDrawable = border
        contentView.clipsContent = clipsContent
        contentView.clipChildren = false
        contentView.clipToPadding = false
        contentView.invalidate()
    }
}
