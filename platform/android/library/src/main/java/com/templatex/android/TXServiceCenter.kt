package com.templatex.android

import android.graphics.drawable.Drawable
import android.util.Log

fun interface TXLogService {
    fun log(level: TXLogLevel, message: String)
}

class TXLogcatLogService(private val tag: String = "TemplateX") : TXLogService {
    override fun log(level: TXLogLevel, message: String) {
        when (level) {
            TXLogLevel.WARNING -> Log.w(tag, message)
            TXLogLevel.ERROR -> Log.e(tag, message)
        }
    }
}

interface TXMonitorService {
    fun onMetric(name: String, durationMs: Double, tags: Map<String, String> = emptyMap())
    fun onError(domain: String, message: String, context: Map<String, String> = emptyMap())
}

object TXServiceCenter {
    @Volatile var imageLoader: TXImageLoader? = null
        private set
    @Volatile var logger: TXLogService? = null
        private set
    @Volatile var monitor: TXMonitorService? = null
        private set

    fun registerImageLoader(loader: TXImageLoader?) { imageLoader = loader }

    @Synchronized fun registerLogger(logger: TXLogService?): Boolean {
        if (!TXLogging.setLogCallback(logger?.let { it::log })) return false
        this.logger = logger
        return true
    }

    fun registerMonitor(monitor: TXMonitorService?) { this.monitor = monitor }

    @Synchronized fun reset() {
        imageLoader = null
        monitor = null
        registerLogger(null)
    }
}

internal object TXNoOpImageLoader : TXImageLoader {
    private val warned = java.util.concurrent.atomic.AtomicBoolean(false)

    override fun load(url: String, completion: (Drawable?) -> Unit): TXImageLoadTask? {
        if (warned.compareAndSet(false, true)) {
            TXServiceCenter.logger?.log(TXLogLevel.WARNING, "No image loader registered")
        }
        completion(null)
        return null
    }
}
