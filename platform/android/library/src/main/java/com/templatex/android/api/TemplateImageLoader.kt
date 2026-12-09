package com.templatex.android

import android.graphics.drawable.Drawable

fun interface TemplateImageLoadTask {
    fun cancel()
}

data class TemplateImageRequest(
    val url: String,
    val targetWidthPx: Int = 0,
    val targetHeightPx: Int = 0,
    val fit: String? = null,
    val placeholder: String? = null,
)

interface TemplateImageLoader {
    // Completion must run on the UI thread. The host owns fetching, caching and URL policy.
    fun load(url: String, completion: (Drawable?) -> Unit): TemplateImageLoadTask?
    fun load(request: TemplateImageRequest, completion: (Drawable?) -> Unit): TemplateImageLoadTask? =
        load(request.url, completion)
}
