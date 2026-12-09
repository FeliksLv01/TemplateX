package com.templatex.android

import android.content.Context
import android.os.Looper
import android.util.SizeF
import android.view.View
import android.widget.FrameLayout
import org.json.JSONObject

class TemplateView @JvmOverloads constructor(context: Context, imageLoader: TemplateImageLoader? = null) : FrameLayout(context), AutoCloseable {
    private val contentView = FrameLayout(context)
    private val templateRender: TemplateRender
    var onAction: ((TemplateActionEvent) -> Unit)?
        get() = templateRender.engine.onAction
        set(value) { ui(); templateRender.engine.onAction = value }
    fun registerActionHandler(type: String, handler: (TemplateActionEvent) -> Unit) =
        templateRender.engine.registerActionHandler(type, handler)
    var onRendered: ((SizeF) -> Unit)? = null
    var onError: ((String) -> Unit)? = null
    val renderedSize: SizeF get() { ui(); return templateRender.renderedSize }
    val isClosed: Boolean get() = templateRender.isClosed

    init {
        ui()
        clipChildren = false
        clipToPadding = false
        addView(contentView, LayoutParams(LayoutParams.MATCH_PARENT, 0))
        templateRender = TemplateRender(contentView, imageLoader ?: TemplateServiceCenter.imageLoader ?: NoOpImageLoader)
        templateRender.onRendered = { size ->
            requestLayout()
            onRendered?.invoke(size)
        }
        templateRender.onError = { message ->
            if (isClosed) requestLayout()
            onError?.invoke(message)
        }
    }

    private fun ui() = check(Looper.myLooper() == Looper.getMainLooper()) { "TemplateView requires UI thread" }
    private fun contentWidth() = (width - paddingLeft - paddingRight).toFloat() / resources.displayMetrics.density

    override fun onMeasure(widthMeasureSpec: Int, heightMeasureSpec: Int) {
        val available = MeasureSpec.getSize(widthMeasureSpec) - paddingLeft - paddingRight
        if (MeasureSpec.getMode(widthMeasureSpec) != MeasureSpec.UNSPECIFIED) {
            templateRender.resize(available.toFloat() / resources.displayMetrics.density)
        }
        super.onMeasure(widthMeasureSpec, heightMeasureSpec)
    }

    override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) {
        super.onSizeChanged(w, h, oldw, oldh)
        templateRender.resize(contentWidth())
    }

    fun loadTemplate(input: String) = loadTemplate(input.toByteArray(Charsets.UTF_8))
    fun loadTemplate(input: ByteArray) { ui(); templateRender.loadTemplate(input, contentWidth()) }
    fun loadTemplate(json: String, prefetchKey: String?) = loadTemplate(json.toByteArray(), prefetchKey)
    fun loadTemplate(input: ByteArray, prefetchKey: String?) {
        ui(); templateRender.loadTemplate(input, contentWidth(), prefetchKey)
    }
    fun loadBinaryTemplate(txbBytes: ByteArray, dataJson: String, prefetchKey: String? = null) {
        ui(); templateRender.loadTemplate(txbBytes, contentWidth(), prefetchKey, dataJson)
    }
    fun updateData(patch: String) { ui(); templateRender.updateData(patch) }
    fun registerComponent(manifest: String, factory: TemplateComponentRegistry.Factory) {
        ui(); templateRender.registerComponent(manifest, factory)
    }
    fun registerCatalogComponent(name: String, factory: TemplateComponentRegistry.CatalogFactory) {
        ui(); templateRender.registerCatalogComponent(name, factory)
    }
    fun viewForId(id: String): View? { ui(); return templateRender.viewForId(id) }
    fun resolvedNode(id: String): JSONObject? { ui(); return templateRender.resolvedNode(id) }

    override fun close() {
        ui()
        onRendered = null
        onError = null
        templateRender.close()
        requestLayout()
    }
}
