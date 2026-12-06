package com.templatex.android

import android.util.SizeF
import android.view.View
import android.widget.FrameLayout
import org.json.JSONObject

internal class TXTemplateRender(host: FrameLayout, imageLoader: TXImageLoader) : AutoCloseable {
    private val engine = TXTemplateEngine(host.context)
    private val renderer = TXNativeRenderer(host, engine, imageLoader)
    private data class Input(val bytes: ByteArray, val data: String?, val key: String?)
    private var pendingTemplate: Input? = null
    private val pendingPatches = mutableListOf<String>()
    private var hasTemplate = false
    private var width: Float? = null
    var onRendered: ((SizeF) -> Unit)? = null
    var onError: ((String) -> Unit)? = null
    val renderedSize: SizeF get() = renderer.renderedSize
    val isClosed: Boolean get() = engine.isClosed

    init {
        engine.onParcel = { operations ->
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

    fun loadTemplate(input: ByteArray, width: Float, key: String? = null, data: String? = null) {
        if (isClosed) return
        pendingTemplate = Input(input.copyOf(), data, key)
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
            val patches = pendingPatches.toList()
            pendingPatches.clear()
            val key = input.key.takeIf { patches.isEmpty() }
            if (input.data == null) engine.loadTemplate(input.bytes, width, key)
            else engine.loadBinaryTemplate(input.bytes, input.data, width, key)
            if (!isClosed) patches.forEach(engine::updateData)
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
