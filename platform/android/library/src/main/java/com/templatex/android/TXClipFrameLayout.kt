package com.templatex.android

import android.content.Context
import android.graphics.Canvas
import android.widget.FrameLayout

class TXClipFrameLayout(context: Context) : FrameLayout(context) {
    var borderDrawable: TXBorderDrawable? = null
    var clipsContent = false

    override fun dispatchDraw(canvas: Canvas) {
        if (!clipsContent) { super.dispatchDraw(canvas); return }
        val saved = canvas.save()
        borderDrawable?.let { canvas.clipPath(it.clipPath(width.toFloat(), height.toFloat())) }
        super.dispatchDraw(canvas)
        canvas.restoreToCount(saved)
    }
}
