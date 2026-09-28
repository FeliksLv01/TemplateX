package com.templatex.android

import android.content.Context
import android.widget.ImageView
import org.json.JSONObject

class NativeImageView(context: Context, private val loader: ImageLoader) : ImageView(context) {
    internal var rendererOwned = false
    private var currentUrl: String? = null
    private var task: ImageLoadTask? = null
    private var generation = 0
    private var fit = "fill"

    fun configure(node: JSONObject) {
        contentDescription = node.optString("description", "")
        fit = node.optString("fit", "fill")
        updateScaleType()
        val url = node.optString("url", "")
        if (url == currentUrl) return
        generation++
        val requestGeneration = generation
        task?.cancel()
        task = null
        setImageDrawable(null)
        currentUrl = url
        if (url.isNotEmpty()) task = loader.load(url) { drawable ->
            if (generation == requestGeneration) {
                setImageDrawable(drawable)
                updateScaleType()
            }
        }
    }

    private fun updateScaleType() {
        scaleType = when (fit) {
            "contain" -> ScaleType.FIT_CENTER
            "cover" -> ScaleType.CENTER_CROP
            "none" -> ScaleType.CENTER
            "scaleDown" -> if ((drawable?.intrinsicWidth ?: 0) <= width &&
                (drawable?.intrinsicHeight ?: 0) <= height) ScaleType.CENTER else ScaleType.FIT_CENTER
            else -> ScaleType.FIT_XY
        }
    }

    override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) {
        super.onSizeChanged(w, h, oldw, oldh)
        if (fit == "scaleDown") updateScaleType()
    }

    internal fun release() {
        generation++
        task?.cancel()
        task = null
        currentUrl = null
        setImageDrawable(null)
    }

    override fun onDetachedFromWindow() {
        if (!rendererOwned) release()
        super.onDetachedFromWindow()
    }
}
