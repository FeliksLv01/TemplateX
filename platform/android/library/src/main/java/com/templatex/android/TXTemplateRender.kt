package com.templatex.android

import android.util.SizeF
import android.view.View
import android.widget.FrameLayout
import org.json.JSONObject

internal class TXTemplateRender(host: FrameLayout, imageLoader: TXImageLoader) : AutoCloseable {
    private val engine = TXTemplateEngine(host.context)
    private val renderer = TXNativeRenderer(host, engine, imageLoader)
    private var pendingTemplate: ByteArray? = null
    private val pendingPatches = mutableListOf<String>()
    private var hasTemplate = false
    private var width: Float? = null
    var onRendered: ((SizeF) -> Unit)? = null
    var onError: ((String) -> Unit)? = null
    val renderedSize: SizeF get() = renderer.renderedSize
    val isClosed: Boolean get() = engine.isClosed

    init {
        engine.onBatch = { operations ->
            if (!isClosed) {
                renderer.apply(operations)
                onRendered?.invoke(renderedSize)
            }
        }
        engine.onError = { message ->
            if (isClosed) renderer.close()
            onError?.invoke(message)
        }
    }

    fun loadTemplate(input: ByteArray, width: Float) {
        if (isClosed) return
        pendingTemplate = input.copyOf()
        pendingPatches.clear()
        resize(width)
    }

    fun updateData(patch: String) {
        if (isClosed) return
        if (pendingTemplate != null) pendingPatches.add(patch)
        else if (hasTemplate) engine.updateData(patch)
        else onError?.invoke("Load a template before updating data")
    }

    fun resize(width: Float) {
        if (isClosed || !width.isFinite() || width <= 0f) return
        val input = pendingTemplate
        if (input != null) {
            pendingTemplate = null
            this.width = width
            hasTemplate = true
            engine.load(input, width)
            val patches = pendingPatches.toList()
            pendingPatches.clear()
            patches.forEach(engine::updateData)
        } else if (hasTemplate && this.width != width) {
            this.width = width
            engine.resize(width)
        }
    }

    fun registerComponent(manifest: String, factory: TXNativeComponentRegistry.Factory) {
        check(!isClosed) { "Template render is closed" }
        engine.components.register(manifest, factory)
    }

    fun registerCatalogComponent(name: String, factory: TXNativeComponentRegistry.CatalogFactory) {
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
