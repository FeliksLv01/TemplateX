package com.templatex.android

import android.content.Context
import android.graphics.Canvas
import android.widget.ImageView
import org.json.JSONObject

class NativeImageView(context: Context, private val loader: ImageLoader) : ImageView(context) {
    internal var rendererOwned = false
    internal var onLoad: ((String, Int, Int) -> Unit)? = null
    internal var onError: ((String) -> Unit)? = null
    private var currentUrl: String? = null
    private var task: ImageLoadTask? = null
    private var placeholderTask: ImageLoadTask? = null
    private var currentPlaceholder: String? = null
    private var generation = 0
    private var fit = "fill"

    fun configure(node: JSONObject) {
        contentDescription = node.optString("description", "")
        fit = node.optString("fit", "fill")
        updateScaleType()
        val url = node.optString("url", "")
        val placeholder = node.optString("placeholder", "")
        if (url == currentUrl && placeholder == currentPlaceholder) return
        generation++
        val requestGeneration = generation
        task?.cancel()
        placeholderTask?.cancel()
        task = null
        placeholderTask = null
        setImageDrawable(null)
        currentUrl = url
        currentPlaceholder = placeholder
        if (placeholder.isNotEmpty()) placeholderTask = loader.load(placeholder) { drawable ->
            if (generation == requestGeneration && this.drawable == null) setImageDrawable(drawable)
        }
        if (url.isNotEmpty()) task = loader.load(url) { drawable ->
            if (generation == requestGeneration) {
                if (drawable != null) {
                    setImageDrawable(drawable)
                    placeholderTask?.cancel()
                    placeholderTask = null
                    onLoad?.invoke(url, drawable.intrinsicWidth, drawable.intrinsicHeight)
                } else onError?.invoke(url)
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

    override fun onDraw(canvas: Canvas) {
        val save = canvas.save()
        canvas.clipRect(0, 0, width, height)
        super.onDraw(canvas)
        canvas.restoreToCount(save)
    }

    internal fun release() {
        generation++
        task?.cancel()
        placeholderTask?.cancel()
        task = null
        placeholderTask = null
        currentUrl = null
        currentPlaceholder = null
        setImageDrawable(null)
    }

    override fun onDetachedFromWindow() {
        if (!rendererOwned) release()
        super.onDetachedFromWindow()
    }
}
