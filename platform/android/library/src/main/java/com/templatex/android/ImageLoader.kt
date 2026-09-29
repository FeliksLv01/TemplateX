package com.templatex.android

import android.content.Context
import android.graphics.BitmapFactory
import android.graphics.drawable.BitmapDrawable
import android.graphics.drawable.Drawable
import android.os.Handler
import android.os.Looper
import java.io.ByteArrayOutputStream
import java.net.HttpURLConnection
import java.net.URL
import java.util.concurrent.Executors
import java.util.concurrent.atomic.AtomicBoolean

fun interface ImageLoadTask {
    fun cancel()
}

interface ImageLoader {
    // Completion must run on the UI thread. The host owns fetching, caching and URL policy.
    fun load(url: String, completion: (Drawable?) -> Unit): ImageLoadTask?
}

class HTTPSImageLoader(context: Context) : ImageLoader, AutoCloseable {
    private val resources = context.applicationContext.resources
    private val worker = Executors.newFixedThreadPool(4)
    private val main = Handler(Looper.getMainLooper())

    override fun load(url: String, completion: (Drawable?) -> Unit): ImageLoadTask? {
        if (!url.startsWith("https://", ignoreCase = true)) {
            main.post { completion(null) }
            return null
        }
        val cancelled = AtomicBoolean(false)
        val request = worker.submit {
            val drawable = runCatching {
                val connection = URL(url).openConnection() as HttpURLConnection
                try {
                    connection.connectTimeout = 5000
                    connection.readTimeout = 10000
                    if (connection.responseCode != 200 || !connection.contentType.orEmpty().startsWith("image/", true) ||
                        connection.contentLengthLong > 12L * 1024 * 1024) return@runCatching null
                    val bytes = ByteArrayOutputStream()
                    connection.inputStream.use { input ->
                        val chunk = ByteArray(8192)
                        while (true) {
                            val count = input.read(chunk)
                            if (count < 0) break
                            if (cancelled.get() || bytes.size() + count > 12 * 1024 * 1024) return@runCatching null
                            bytes.write(chunk, 0, count)
                        }
                    }
                    BitmapFactory.decodeByteArray(bytes.toByteArray(), 0, bytes.size())?.let { BitmapDrawable(resources, it) }
                } finally { connection.disconnect() }
            }.getOrNull()
            if (!cancelled.get()) main.post { if (!cancelled.get()) completion(drawable) }
        }
        return ImageLoadTask { cancelled.set(true); request.cancel(true) }
    }

    override fun close() { worker.shutdownNow() }
}
