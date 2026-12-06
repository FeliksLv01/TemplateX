package com.templatex.android

import android.graphics.Color
import android.graphics.drawable.GradientDrawable
import android.view.View
import android.widget.Button
import kotlin.math.roundToInt

internal class TXViewStyler(private val density: Float) {
    private fun dp(value: Double) = (value * density).roundToInt()

    fun apply(ui: TXPlatformUI, view: View) {
        val node = ui.node
        (ui.mountView ?: view).visibility = if (node.typed.display == "none") View.GONE else View.VISIBLE
        (ui.mountView ?: view).alpha = node.typed.opacity.toFloat()
        val radius = if (node.type == "Card") 12f else if (node.type == "Button") 10f else 0f
        val clipsContent = node.typed.overflow == "hidden"
        ui.border.configure(node.typed, radius, node.type == "Card")
        ui.mountView?.configure(node.typed, ui.border)
        if (view is TXNativeCardView) {
            view.setContentColor(if (node.typed.backgroundColor.isNotEmpty()) txColor(node.typed.backgroundColor) else Color.WHITE)
            view.shadowEnabled = node.typed.boxShadow == null
            view.configure(ui.border, clipsContent)
            return
        }
        val background = node.typed.backgroundColor
        val color = if (background.isNotEmpty()) txColor(background)
                    else if (node.type == "Divider") txColor(node.typed.dividerColor)
                    else if (view is Button) 0xff245d4c.toInt() else Color.TRANSPARENT
        view.background = GradientDrawable().apply {
            setColor(color)
            cornerRadii = ui.border.radii(dp(node.width).toFloat(), dp(node.height).toFloat())
        }
        (view as? TXClipFrameLayout)?.apply { borderDrawable = ui.border; this.clipsContent = clipsContent }
        (view as? TXNativeRichTextView)?.clipBorder = ui.border.takeIf { clipsContent }
        (view as? TXNativeTextView)?.apply { borderDrawable = ui.border; this.clipsContent = clipsContent }
        (view as? TXNativeImageView)?.apply {
            borderDrawable = ui.border; this.clipsContent = clipsContent
            val widths = ui.border.widths()
            setPadding(widths[3].toInt(), widths[0].toInt(), widths[1].toInt(), widths[2].toInt())
        }
        view.clipToOutline = false
    }
}
