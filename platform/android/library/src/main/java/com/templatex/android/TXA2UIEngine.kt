package com.templatex.android

import android.content.Context
import android.os.Looper
import org.json.JSONArray
import org.json.JSONObject
import java.time.Instant

/** Complete A2UI messages in; the ordinary typed TXTemplateEngine renders the resulting input. */
class TXA2UIEngine(private val context: Context) : AutoCloseable {
    var onBatch: ((TXTemplateEngine, JSONArray) -> Unit)? = null
    var onError: ((String) -> Unit)? = null
    var onAction: ((String) -> Unit)? = null
    var onDeleted: (() -> Unit)? = null
    private var processor = 0L
    private var renderer: TXTemplateEngine? = null
    private var template: String? = null
    private var dataKeys = emptySet<String>()
    private var width = 390f
    init { ui(); processor = TXTemplateEngine.createA2UIProcessor(); check(processor != 0L) { "A2UI creation failed" } }
    private fun ui() = check(Looper.myLooper() == Looper.getMainLooper()) { "TXA2UIEngine requires UI thread" }
    private fun alive() { ui(); check(processor != 0L) { "A2UI runtime is closed" } }
    private fun objectValue(value: String): JSONObject = JSONObject(value).also {
        if (it.has("error")) error(it.getString("error"))
    }
    private fun renderEngine(): TXTemplateEngine {
        renderer?.let { return it }
        return TXTemplateEngine(context).also { runtime ->
            runtime.onBatch = { onBatch?.invoke(runtime, it) }
            runtime.onError = {
                val report = onError
                if (runtime.isClosed) close()
                report?.invoke(it)
            }
            renderer = runtime
        }
    }
    fun applyMessage(message: String, width: Float = this.width) {
        alive(); require(width.isFinite() && width in 160f..4096f) { "Invalid width" }
        val result = objectValue(TXTemplateEngine.applyA2UIMessage(processor, message))
        this.width = width
        if (result.optBoolean("deleted")) { deleteSurface(); return }
        val input = result.optJSONObject("templateInput") ?: return
        val nextTemplate = input.getJSONObject("template").toString()
        val data = input.getJSONObject("data")
        val keys = data.keys().asSequence().toSet()
        val runtime = renderEngine()
        if (template == nextTemplate && keys.containsAll(dataKeys)) {
            runtime.updateData(data.toString())
            runtime.resize(width)
        } else runtime.load(input.toString().toByteArray(), width)
        template = nextTemplate; dataKeys = keys
    }
    fun action(componentId: String): String {
        alive()
        val action = objectValue(TXTemplateEngine.getA2UIEvent(processor, componentId))
        action.put("timestamp", Instant.now().toString())
        return JSONObject().put("version", "v0.9.1").put("action", action).toString()
    }
    fun dispatch(componentId: String) {
        alive()
        try { onAction?.invoke(action(componentId)) } catch (failure: Exception) { onError?.invoke(failure.toString()) }
    }
    fun resize(width: Float) {
        alive(); require(width.isFinite() && width in 160f..4096f)
        this.width = width; renderer?.resize(width)
    }
    private fun deleteSurface() {
        renderer?.close(); renderer = null
        template = null; dataKeys = emptySet()
        onDeleted?.invoke()
    }
    fun reset() {
        alive()
        val next = TXTemplateEngine.createA2UIProcessor()
        check(next != 0L) { "A2UI creation failed" }
        TXTemplateEngine.destroyA2UIProcessor(processor); processor = next
        deleteSurface()
    }
    override fun close() {
        ui()
        if (processor == 0L) return
        val old = processor; processor = 0L
        renderer?.close(); renderer = null
        TXTemplateEngine.destroyA2UIProcessor(old)
        template = null; dataKeys = emptySet()
        onBatch = null; onError = null; onAction = null; onDeleted = null
    }
}
