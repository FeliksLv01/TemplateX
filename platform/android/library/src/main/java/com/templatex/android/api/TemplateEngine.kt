package com.templatex.android

import android.content.Context
import android.os.Handler
import android.os.HandlerThread
import android.os.Looper
import android.os.Process
import android.view.Choreographer
import org.json.JSONObject
import org.json.JSONArray

class TemplateEngine(context: Context, private val debugSnapshots: Boolean = false) : AutoCloseable {
    companion object {
        init { System.loadLibrary("templatex_jni") }
        @JvmStatic private external fun setLogSink(sink: LogSink?): Boolean
        /**
         * Replaces the process-wide host logger; null disables it. No default output.
         * Called synchronously on emitting threads, possibly concurrently: do not
         * block or touch UI. Replacement does not wait for in-flight callbacks.
         * Returns false on native registration failure; the old logger stays active.
         */
        internal fun setLogCallback(callback: ((TemplateLogLevel, String) -> Unit)?): Boolean =
            setLogSink(callback?.let { LogSink(it) })
        @JvmStatic private fun measure(runtime: TemplateEngine?, text: ByteArray, size: Float, weight: Int,
            lines: Int, align: Int, lineHeight: Float, spacing: Float, width: Float, mode: Int, rich: Boolean): FloatArray {
            val alignment = when (align) { 1 -> TextAlign.CENTER; 2 -> TextAlign.RIGHT; else -> TextAlign.LEFT }
            if (rich) return (runtime?.textMeasurer ?: NativeTextMeasurer.standard).measureRich(
                TextSpec(text.toString(Charsets.UTF_8),size.toDouble(),weight,lines,alignment,lineHeight.toDouble(),spacing.toDouble(),""),width,mode)
            return (runtime?.textMeasurer ?: NativeTextMeasurer.standard).measure(
                text.toString(Charsets.UTF_8), size, weight, lines, alignment.wireName, lineHeight, spacing, width, mode)
        }
        @JvmStatic private external fun create(runtime: TemplateEngine, debugSnapshots: Boolean, standardDensity: Boolean): Long
        @JvmStatic private external fun destroy(handle: Long)
        @JvmStatic private external fun runTask(task: Long)
        @JvmStatic private external fun load(handle: Long, input: ByteArray, data: ByteArray?, width: Float, key: ByteArray?)
        @JvmStatic @JvmName("reservePrefetch") internal external fun reservePrefetch(key: ByteArray): Long
        @JvmStatic @JvmName("preparePrefetch") internal external fun preparePrefetch(key: ByteArray, ticket: Long, input: ByteArray,
            data: ByteArray?, width: Float, count: Int, theme: ByteArray): Boolean
        @JvmStatic @JvmName("cancelPrefetch") internal external fun cancelPrefetch(key: ByteArray)
        @JvmStatic @JvmName("clearPrefetch") internal external fun clearPrefetch()
        @JvmStatic private external fun registerComponent(handle: Long, manifest: ByteArray)
        @JvmStatic private external fun dispatch(handle: Long, event: ByteArray, payload: ByteArray)
        @JvmStatic private external fun update(handle: Long, json: ByteArray)
        @JvmStatic private external fun updateTheme(handle: Long, json: ByteArray)
        @JvmStatic private external fun setListWindow(handle: Long, id: ByteArray, first: Int, count: Int)
        @JvmStatic private external fun resize(handle: Long, width: Float)
        @JvmStatic private external fun a2uiCreate(): Long
        @JvmStatic private external fun a2uiDestroy(handle: Long)
        @JvmStatic private external fun a2uiApply(handle: Long, message: ByteArray): ByteArray
        @JvmStatic private external fun a2uiEvent(handle: Long, id: ByteArray): ByteArray
        internal fun createA2UIProcessor() = a2uiCreate()
        internal fun destroyA2UIProcessor(handle: Long) = a2uiDestroy(handle)
        internal fun applyA2UIMessage(handle: Long, message: String) = a2uiApply(handle, message.toByteArray()).toString(Charsets.UTF_8)
        internal fun getA2UIEvent(handle: Long, id: String) = a2uiEvent(handle, id.toByteArray()).toString(Charsets.UTF_8)
    }
    private class LogSink(private val callback: (TemplateLogLevel, String) -> Unit) {
        @Suppress("unused") // Called by JNI; kept by consumer-rules.pro.
        private fun onLog(level: Int, message: ByteArray) {
            callback(if (level == 1) TemplateLogLevel.WARNING else TemplateLogLevel.ERROR, message.toString(Charsets.UTF_8))
        }
    }
    private object EngineQueue {
        private val thread = HandlerThread("TemplateX-Engine", Process.THREAD_PRIORITY_DISPLAY).apply { start() }
        val handler = Handler(thread.looper)
    }
    private val worker = EngineQueue.handler
    private val main = Handler(Looper.getMainLooper())
    val textMeasurer = NativeTextMeasurer.forContext(context)
    val components = TemplateComponentRegistry(this)
    var onSnapshot: ((JSONObject) -> Unit)? = null
    internal var onParcel: ((java.nio.ByteBuffer) -> Unit)? = null
    var onAction: ((TemplateActionEvent) -> Unit)? = null
    private val actionHandlers = mutableMapOf<String, (TemplateActionEvent) -> Unit>()
    fun registerActionHandler(type: String, handler: (TemplateActionEvent) -> Unit) {
        ui()
        actionHandlers[type] = handler
    }
    private fun actions(bytes: ByteArray) {
        ui()
        runCatching {
            val batch = JSONObject(bytes.toString(Charsets.UTF_8)).getJSONArray("actions")
            for (index in 0 until batch.length()) {
                if (isClosed) return
                val record = batch.getJSONObject(index)
                val event = TemplateActionEvent(record.getString("type"), record.getString("params_json"),
                    record.getString("target_id"), record.getString("event_type"))
                onAction?.invoke(event)
                if (!isClosed) actionHandlers[event.type]?.invoke(event)
            }
        }.onFailure { onError?.invoke(it.toString()) }
    }
    var onBatch: ((JSONArray) -> Unit)? = null
    var onError: ((String) -> Unit)? = null
    private var handle = 0L
    private var themeObserver: AutoCloseable? = null
    val isClosed: Boolean get() { ui(); return handle == 0L }
    private var committed = 0L
    init {
        ui(); handle = create(this, debugSnapshots, textMeasurer === NativeTextMeasurer.standard); check(handle != 0L)
        updateTheme(handle, TemplateConfiguration.themeJSON.toByteArray())
        val weak = java.lang.ref.WeakReference(this)
        themeObserver = TemplateConfiguration.observe { json ->
            weak.get()?.let { runtime ->
                if (runtime.handle != 0L) runtime.nativeCall { updateTheme(runtime.handle, json.toByteArray()) }
            }
        }
    }
    private fun ui() = check(Looper.myLooper() == Looper.getMainLooper()) { "TemplateEngine requires UI thread" }
    private fun alive() { ui(); check(handle != 0L) { "TemplateEngine is closed" } }
    // Called by any native runner. Teardown tasks must still run after close.
    @Suppress("unused")
    private fun postTask(task: Long): Boolean = main.post { nativeCall { runTask(task) } }
    @Suppress("unused")
    private fun postWorkerTask(task: Long): Boolean = worker.post {
        try {
            runTask(task)
        } catch (failure: Exception) {
            main.post { if (!isClosed) handleNativeFailure(failure) }
        }
    }
    @Suppress("unused")
    private fun isWorkerThread(): Boolean = Looper.myLooper() == worker.looper
    @Suppress("unused")
    private fun postFrameTask(task: Long): Boolean {
        ui()
        Choreographer.getInstance().postFrameCallback { nativeCall { runTask(task) } }
        return true
    }
    @Suppress("unused")
    private fun applyBatch(batch: java.nio.ByteBuffer): Boolean {
        ui()
        if (handle == 0L) return false
        return try {
            onParcel?.invoke(batch)
            onBatch?.invoke(RenderParcel(batch).toJSONArray())
            handle != 0L
        } catch (failure: Exception) {
            val report = onError
            close(); report?.invoke(failure.toString())
            false
        }
    }
    @Suppress("unused")
    private fun commit(sequence: Long, snapshot: ByteArray, error: ByteArray) {
        ui()
        if (handle == 0L || sequence <= committed) return
        committed = sequence
        try {
            val value = JSONObject(snapshot.toString(Charsets.UTF_8))
            if (value.has("error")) onError?.invoke(value.getString("error")) else onSnapshot?.invoke(value)
            // Operation errors arrive independently, even when a visual commit is coalesced.
        } catch (failure: Exception) {
            onError?.invoke(failure.toString())
        }
    }
    @Suppress("unused")
    private fun operation(sequence: Long, error: ByteArray) {
        ui()
        if (handle != 0L && error.isNotEmpty()) {
            val text = error.toString(Charsets.UTF_8)
            val report = onError
            if (sequence == 0L) close()
            report?.invoke(runCatching { JSONObject(text).getString("error") }.getOrDefault(text))
        }
    }
    private inline fun nativeCall(operation: () -> Unit) {
        try { operation() } catch (failure: Exception) { handleNativeFailure(failure) }
    }
    private fun handleNativeFailure(failure: Exception) {
        val report = onError
        close()
        report?.invoke(failure.toString())
    }
    private var layoutWidth = 390f

    fun loadTemplate(json: String, prefetchKey: String? = null) = loadTemplate(json, layoutWidth, prefetchKey)
    fun loadBinaryTemplate(txbBytes: ByteArray, dataJson: String, prefetchKey: String? = null) =
        loadBinaryTemplate(txbBytes, dataJson, layoutWidth, prefetchKey)

    fun load(json: ByteArray, width: Float) = loadTemplate(json, width)
    fun loadTemplate(json: ByteArray, width: Float, prefetchKey: String? = null) {
        alive(); if (width in 160f..4096f) layoutWidth = width
        nativeCall { load(handle, json, null, width, prefetchKey?.toByteArray()) }
    }
    fun loadTemplate(json: String, width: Float, prefetchKey: String? = null) =
        loadTemplate(json.toByteArray(), width, prefetchKey)
    fun loadBinaryTemplate(txbBytes: ByteArray, dataJson: String, width: Float, prefetchKey: String? = null) {
        alive(); if (width in 160f..4096f) layoutWidth = width
        nativeCall { load(handle, txbBytes, dataJson.toByteArray(), width, prefetchKey?.toByteArray()) }
    }
    fun registerComponent(manifest: String) { alive(); nativeCall { registerComponent(handle, manifest.toByteArray()) } }
    fun dispatch(event: String, payload: String = "{}") { alive(); nativeCall { dispatch(handle, event.toByteArray(), payload.toByteArray()) } }
    fun updateData(json: String) { alive(); nativeCall { update(handle, json.toByteArray()) } }
    fun setListWindow(id: String, first: Int, count: Int) { alive(); nativeCall { setListWindow(handle, id.toByteArray(), first, count) } }
    fun resize(width: Float) {
        alive(); if (width in 160f..4096f) layoutWidth = width
        nativeCall { resize(handle, width) }
    }
    override fun close() {
        ui()
        themeObserver?.close(); themeObserver = null
        val old = handle
        onAction = null
        actionHandlers.clear()
        handle = 0L; onSnapshot = null; onBatch = null; onParcel = null; onError = null
        if (old != 0L) destroy(old)
    }
}
