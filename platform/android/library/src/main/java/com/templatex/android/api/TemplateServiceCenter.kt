package com.templatex.android

import android.graphics.drawable.Drawable
import android.util.Log

fun interface TemplateLogService {
    fun log(level: TemplateLogLevel, message: String)
}

class TemplateLogcatLogService(private val tag: String = "TemplateX") : TemplateLogService {
    override fun log(level: TemplateLogLevel, message: String) {
        when (level) {
            TemplateLogLevel.WARNING -> Log.w(tag, message)
            TemplateLogLevel.ERROR -> Log.e(tag, message)
        }
    }
}

interface TemplateMonitorService {
    fun onMetric(name: String, durationMs: Double, tags: Map<String, String> = emptyMap())
    fun onError(domain: String, message: String, context: Map<String, String> = emptyMap())
}

object TemplateServiceCenter {
    @Volatile var imageLoader: TemplateImageLoader? = null
        private set
    @Volatile var logger: TemplateLogService? = null
        private set
    @Volatile var monitor: TemplateMonitorService? = null
        private set
    @Volatile var components: TemplateComponentRegistry = TemplateComponentRegistry()
        private set

    fun registerImageLoader(loader: TemplateImageLoader?) { imageLoader = loader }

    fun registerComponent(manifest: String, factory: TemplateComponentRegistry.Factory) {
        components.register(manifest, factory)
    }

    fun registerComponents(registry: TemplateComponentRegistry) {
        components = registry
    }

    @Synchronized fun registerLogger(logger: TemplateLogService?): Boolean {
        if (!TemplateLogging.setLogCallback(logger?.let { it::log })) return false
        this.logger = logger
        return true
    }

    fun registerMonitor(monitor: TemplateMonitorService?) { this.monitor = monitor }

    @Synchronized fun reset() {
        imageLoader = null
        monitor = null
        components = TemplateComponentRegistry()
        registerLogger(null)
    }
}

internal object NoOpImageLoader : TemplateImageLoader {
    private val warned = java.util.concurrent.atomic.AtomicBoolean(false)

    override fun load(url: String, completion: (Drawable?) -> Unit): TemplateImageLoadTask? {
        if (warned.compareAndSet(false, true)) {
            TemplateServiceCenter.logger?.log(TemplateLogLevel.WARNING, "No image loader registered")
        }
        completion(null)
        return null
    }
}
