package com.templatex.android

import android.content.Context
import android.graphics.Color
import android.graphics.drawable.GradientDrawable
import android.widget.FrameLayout
import kotlin.math.roundToInt

class NativeCardView(context: Context) : FrameLayout(context) {
    init {
        val density = resources.displayMetrics.density
        background = GradientDrawable().apply {
            setColor(Color.WHITE)
            cornerRadius = 12 * density
            setStroke((density).roundToInt().coerceAtLeast(1), 0xffe1e9e3.toInt())
        }
    }
}
