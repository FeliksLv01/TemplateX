package com.templatex.android

import android.graphics.Color
import android.graphics.drawable.GradientDrawable
import android.view.View
import android.widget.Button
import kotlin.math.roundToInt

private enum class DisplayMode(val wireName: String) { FLEX("flex"), NONE("none") }

internal class ViewStyler(private val density: Float) {
    private fun dp(value: Double) = (value * density).roundToInt()

    fun apply(ui: Component, view: View) {
        val node = ui.node
        (ui.mountView ?: view).visibility = if (node.typed.display == DisplayMode.NONE.wireName) View.GONE else View.VISIBLE
        (ui.mountView ?: view).alpha = node.typed.opacity.toFloat()
        val radius = if (node.componentType == ComponentType.CARD) 12f else if (node.componentType == ComponentType.BUTTON) 10f else 0f
        val clipsContent = node.typed.overflow == Overflow.HIDDEN
        ui.border.configure(node.typed, radius, node.componentType == ComponentType.CARD)
        ui.mountView?.configure(node.typed, ui.border)
        if (view is NativeCardView) {
            view.setContentColor(if (node.typed.backgroundColor.isNotEmpty()) txColor(node.typed.backgroundColor) else Color.WHITE)
            view.shadowEnabled = node.typed.boxShadow == null
            view.configure(ui.border, clipsContent)
            return
        }
        val background = node.typed.backgroundColor
        val color = if (background.isNotEmpty()) txColor(background)
                    else if (node.componentType == ComponentType.DIVIDER) txColor(node.typed.dividerColor)
                    else if (view is Button) 0xff245d4c.toInt() else Color.TRANSPARENT
        view.background = GradientDrawable().apply {
            setColor(color)
            cornerRadii = ui.border.radii(dp(node.width).toFloat(), dp(node.height).toFloat())
        }
        (view as? ClipFrameLayout)?.apply { borderDrawable = ui.border; this.clipsContent = clipsContent }
        (view as? NativeRichTextView)?.clipBorder = ui.border.takeIf { clipsContent }
        (view as? NativeTextView)?.apply { borderDrawable = ui.border; this.clipsContent = clipsContent }
        (view as? NativeImageView)?.apply {
            borderDrawable = ui.border; this.clipsContent = clipsContent
            val widths = ui.border.widths()
            setPadding(widths[3].toInt(), widths[0].toInt(), widths[1].toInt(), widths[2].toInt())
        }
        view.clipToOutline = false
    }
}
