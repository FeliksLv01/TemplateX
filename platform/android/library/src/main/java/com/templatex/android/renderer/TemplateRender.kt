package com.templatex.android

import android.util.SizeF
import android.view.View
import android.widget.FrameLayout
import org.json.JSONObject

internal class TemplateRender(host: FrameLayout, imageLoader: TemplateImageLoader) : AutoCloseable {
    val engine = TemplateEngine(host.context)
    private val renderer = NativeRenderer(host, engine, imageLoader)
    private data class Input(val bytes: ByteArray, val data: String?, val key: String?)
    private var pendingTemplate: Input? = null
    private val pendingPatches = mutableListOf<String>()
    private var hasTemplate = false
    private var width: Float? = null
    var onRendered: ((SizeF) -> Unit)? = null
    var onError: ((String) -> Unit)? = null
    val renderedSize: SizeF get() = renderer.renderedSize
    val isClosed: Boolean get() = engine.isClosed

    private var loadStart: Long? = null
    private var updateStart: Long? = null

    private fun finishMetrics() {
        if (loadStart == null && updateStart == null) return
        val load = loadStart
        val update = updateStart
        loadStart = null
        updateStart = null
        val monitor = TemplateServiceCenter.monitor ?: return
        val end = System.nanoTime()
        load?.let { monitor.onMetric("template.load", (end - it) / 1e6) }
        update?.let { monitor.onMetric("template.update", (end - it) / 1e6) }
    }

    private fun reportError(message: String) {
        loadStart = null
        updateStart = null
        TemplateServiceCenter.monitor?.onError("render", message)
        onError?.invoke(message)
    }

    private fun applyPatch(patch: String) {
        if (updateStart == null && TemplateServiceCenter.monitor != null) updateStart = System.nanoTime()
        engine.updateData(patch)
    }

    init {
        TemplateServiceCenter.components.installInto(engine.components)
        engine.onParcel = { operations ->
            if (!isClosed) {
                renderer.apply(operations)
                finishMetrics()
                onRendered?.invoke(renderedSize)
            }
        }
        engine.onError = { message ->
            if (isClosed) renderer.close()
            reportError(message)
        }
    }

    fun loadTemplate(input: ByteArray, width: Float, key: String? = null, data: String? = null) {
        if (isClosed) return
        pendingTemplate = Input(input.copyOf(), data, key)
        pendingPatches.clear()
        resize(width)
    }

    fun updateData(patch: String) {
        if (isClosed) return
        if (pendingTemplate != null) pendingPatches.add(patch)
        else if (hasTemplate) applyPatch(patch)
        else reportError("Load a template before updating data")
    }

    fun resize(width: Float) {
        if (isClosed || !width.isFinite() || width <= 0f) return
        val input = pendingTemplate
        if (input != null) {
            pendingTemplate = null
            this.width = width
            hasTemplate = true
            val patches = pendingPatches.toList()
            pendingPatches.clear()
            val key = input.key.takeIf { patches.isEmpty() }
            if (TemplateServiceCenter.monitor != null) loadStart = System.nanoTime()
            if (input.data == null) engine.loadTemplate(input.bytes, width, key)
            else engine.loadBinaryTemplate(input.bytes, input.data, width, key)
            if (!isClosed) patches.forEach(::applyPatch)
        } else if (hasTemplate && this.width != width) {
            this.width = width
            engine.resize(width)
        }
    }

    fun registerComponent(manifest: String, factory: TemplateComponentRegistry.Factory) {
        check(!isClosed) { "Template render is closed" }
        engine.components.register(manifest, factory)
    }

    fun registerCatalogComponent(name: String, factory: TemplateComponentRegistry.CatalogFactory) {
        check(!isClosed) { "Template render is closed" }
        engine.components.registerCatalog(name, factory)
    }

    fun viewForId(id: String): View? = renderer.viewForId(id)
    fun resolvedNode(id: String): JSONObject? = renderer.resolvedNode(id)

    override fun close() {
        pendingTemplate = null
        pendingPatches.clear()
        onRendered = null
        onError = null
        engine.close()
        renderer.close()
    }
}
