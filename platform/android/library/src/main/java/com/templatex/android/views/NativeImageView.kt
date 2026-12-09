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
    private var fit = ImageFit.FILL

    internal fun configure(parameters: GeneratedImageProperties, targetWidth: Int, targetHeight: Int) {
        configure(parameters.url, parameters.placeholder, parameters.description, parameters.fit, targetWidth, targetHeight)
    }

    fun configure(node: JSONObject) {
        configure(node.optString("url", ""), node.optString("placeholder", ""),
            node.optString("description", ""), ImageFit.fromWireName(node.optString("fit", "fill")) ?: ImageFit.FILL)
    }

    private fun configure(url: String, placeholder: String, description: String, fit: ImageFit,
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
        if (placeholder.isNotEmpty()) placeholderTask = loader.load(TemplateImageRequest(placeholder, targetWidth, targetHeight, fit.wireName)) { drawable ->
            if (generation == requestGeneration && this.drawable == null) setImageDrawable(drawable)
        }
        if (url.isNotEmpty()) task = loader.load(TemplateImageRequest(url, targetWidth, targetHeight, fit.wireName, placeholder.ifEmpty { null })) { drawable ->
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
            ImageFit.CONTAIN -> ScaleType.FIT_CENTER
            ImageFit.COVER -> ScaleType.CENTER_CROP
            ImageFit.NONE -> ScaleType.CENTER
            ImageFit.SCALE_DOWN -> if ((drawable?.intrinsicWidth ?: 0) <= width &&
                (drawable?.intrinsicHeight ?: 0) <= height) ScaleType.CENTER else ScaleType.FIT_CENTER
            ImageFit.FILL -> ScaleType.FIT_XY
        }
    }

    override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) {
        super.onSizeChanged(w, h, oldw, oldh)
        if (fit == ImageFit.SCALE_DOWN) updateScaleType()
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
        fit = ImageFit.FILL
        updateScaleType()
        setImageDrawable(null)
    }

    override fun onDetachedFromWindow() {
        if (!rendererOwned) release()
        super.onDetachedFromWindow()
    }
}
