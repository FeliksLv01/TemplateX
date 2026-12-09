package com.templatex.android

import android.graphics.drawable.Drawable

fun interface TXImageLoadTask {
    fun cancel()
}

data class TXImageRequest(
    val url: String,
    val targetWidthPx: Int = 0,
    val targetHeightPx: Int = 0,
    val fit: String? = null,
    val placeholder: String? = null,
)

interface TXImageLoader {
    // Completion must run on the UI thread. The host owns fetching, caching and URL policy.
    fun load(url: String, completion: (Drawable?) -> Unit): TXImageLoadTask?
    fun load(request: TXImageRequest, completion: (Drawable?) -> Unit): TXImageLoadTask? =
        load(request.url, completion)
}
