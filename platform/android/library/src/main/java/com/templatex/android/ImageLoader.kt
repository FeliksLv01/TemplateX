package com.templatex.android

import android.graphics.drawable.Drawable

fun interface ImageLoadTask {
    fun cancel()
}

interface ImageLoader {
    // Completion must run on the UI thread. The host owns fetching, caching and URL policy.
    fun load(url: String, completion: (Drawable?) -> Unit): ImageLoadTask?
}
