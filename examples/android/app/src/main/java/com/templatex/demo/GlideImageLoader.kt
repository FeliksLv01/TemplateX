package com.templatex.demo

import android.content.Context
import android.graphics.drawable.Drawable
import android.os.Looper
import com.bumptech.glide.Glide
import com.bumptech.glide.RequestManager
import com.bumptech.glide.request.target.CustomTarget
import com.bumptech.glide.request.transition.Transition
import com.templatex.android.ImageLoader
import com.templatex.android.ImageLoadTask

class GlideImageLoader(context: Context) : ImageLoader, AutoCloseable {
    private val manager: RequestManager = Glide.with(context.applicationContext)
    private val targets = mutableSetOf<CustomTarget<Drawable>>()
    private var closed = false

    override fun load(url: String, completion: (Drawable?) -> Unit): ImageLoadTask? {
        check(Looper.myLooper() == Looper.getMainLooper())
        check(!closed)
        if (!url.startsWith("https://", ignoreCase = true)) {
            completion(null)
            return null
        }
        var cancelled = false
        val target = object : CustomTarget<Drawable>() {
            override fun onResourceReady(resource: Drawable, transition: Transition<in Drawable>?) {
                if (!cancelled && !closed) completion(resource)
            }

            override fun onLoadFailed(errorDrawable: Drawable?) {
                if (!cancelled && !closed) completion(null)
            }

            override fun onLoadCleared(placeholder: Drawable?) {
                if (!cancelled && !closed) completion(null)
            }
        }
        targets.add(target)
        manager.asDrawable().load(url).into(target)
        return ImageLoadTask {
            check(Looper.myLooper() == Looper.getMainLooper())
            cancelled = true
            targets.remove(target)
            manager.clear(target)
        }
    }

    override fun close() {
        check(Looper.myLooper() == Looper.getMainLooper())
        if (closed) return
        closed = true
        targets.toList().forEach(manager::clear)
        targets.clear()
    }
}
