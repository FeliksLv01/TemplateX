package com.templatex.android

import android.content.Context
import android.graphics.Canvas
import android.widget.ImageView
import org.json.JSONObject

class NativeImageView(context: Context, private val loader: TemplateImageLoader) : ImageView(context) {
    internal var borderDrawable: BorderDrawable? = null
    internal var clipsContent = true
    internal var rendererOwned = false
    internal var onLoad: ((String, Int, Int) -> Unit)? = null
    internal var onError: ((String) -> Unit)? = null
    private var currentUrl: String? = null
    private var task: TemplateImageLoadTask? = null
    private var placeholderTask: TemplateImageLoadTask? = null
    private var currentPlaceholder: String? = null
    private var generation = 0
    private var fit = "fill"

    internal fun configure(parameters: GeneratedImageProperties, targetWidth: Int, targetHeight: Int) {
        configure(parameters.url, parameters.placeholder, parameters.description, parameters.fit, targetWidth, targetHeight)
    }

    fun configure(node: JSONObject) {
        configure(node.optString("url", ""), node.optString("placeholder", ""),
            node.optString("description", ""), node.optString("fit", "fill"))
    }

    private fun configure(url: String, placeholder: String, description: String, fit: String,
                          targetWidth: Int = width, targetHeight: Int = height) {
        contentDescription = description
        this.fit = fit
        updateScaleType()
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
        if (placeholder.isNotEmpty()) placeholderTask = loader.load(TemplateImageRequest(placeholder, targetWidth, targetHeight, fit)) { drawable ->
            if (generation == requestGeneration && this.drawable == null) setImageDrawable(drawable)
        }
        if (url.isNotEmpty()) task = loader.load(TemplateImageRequest(url, targetWidth, targetHeight, fit, placeholder.ifEmpty { null })) { drawable ->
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
        if (clipsContent) borderDrawable?.let { canvas.clipPath(it.contentClipPath(width.toFloat(), height.toFloat())) }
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
        fit = "fill"
        updateScaleType()
        setImageDrawable(null)
    }

    override fun onDetachedFromWindow() {
        if (!rendererOwned) release()
        super.onDetachedFromWindow()
    }
}
