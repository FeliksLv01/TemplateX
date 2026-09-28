package com.templatex.android

import android.content.Context
import android.os.Handler
import android.os.Looper
import android.view.Choreographer
import org.json.JSONObject
import org.json.JSONArray

class Runtime(context: Context, private val snapshotCompatibility: Boolean = false) : AutoCloseable {
    companion object {
        init { System.loadLibrary("templatex_jni") }
        @JvmStatic private external fun setLogSink(sink: LogSink?): Boolean
        /**
         * Replaces the process-wide host logger; null disables it. No default output.
         * Called synchronously on emitting threads, possibly concurrently: do not
         * block or touch UI. Replacement does not wait for in-flight callbacks.
         * Returns false on native registration failure; the old logger stays active.
         */
        @JvmStatic fun setLogCallback(callback: ((LogLevel, String) -> Unit)?): Boolean =
            setLogSink(callback?.let { LogSink(it) })
        @JvmStatic private external fun create(runtime: Runtime, snapshotCompatibility: Boolean): Long
        @JvmStatic private external fun destroy(handle: Long)
        @JvmStatic private external fun runTask(task: Long)
        @JvmStatic private external fun load(handle: Long, json: ByteArray, width: Float)
        @JvmStatic private external fun registerComponent(handle: Long, manifest: ByteArray)
        @JvmStatic private external fun dispatch(handle: Long, event: ByteArray, payload: ByteArray)
        @JvmStatic private external fun update(handle: Long, json: ByteArray)
        @JvmStatic private external fun resize(handle: Long, width: Float)
    }
    enum class LogLevel { WARNING, ERROR }
    private class LogSink(private val callback: (LogLevel, String) -> Unit) {
        @Suppress("unused") // Called by JNI; kept by consumer-rules.pro.
        private fun onLog(level: Int, message: ByteArray) {
            callback(if (level == 1) LogLevel.WARNING else LogLevel.ERROR, message.toString(Charsets.UTF_8))
        }
    }
    private val main = Handler(Looper.getMainLooper())
    val textMeasurer = NativeTextMeasurer(context)
    val components = NativeComponentRegistry(this)
    var onSnapshot: ((JSONObject) -> Unit)? = null
    var onBatch: ((JSONArray) -> Unit)? = null
    var onError: ((String) -> Unit)? = null
    private var handle = 0L
    private var committed = 0L
    init { ui(); handle = create(this, snapshotCompatibility); check(handle != 0L) }
    private fun ui() = check(Looper.myLooper() == Looper.getMainLooper()) { "Runtime requires UI thread" }
    private fun alive() { ui(); check(handle != 0L) { "Runtime is closed" } }
    // Called by any native runner. Teardown tasks must still run after close.
    @Suppress("unused")
    private fun postTask(task: Long): Boolean = main.post { runTask(task) }
    @Suppress("unused")
    private fun postFrameTask(task: Long): Boolean {
        ui()
        Choreographer.getInstance().postFrameCallback { runTask(task) }
        return true
    }
    @Suppress("unused")
    private fun measure(json: ByteArray, w: Float, wm: Int, h: Float, hm: Int): FloatArray {
        check(Looper.myLooper() != Looper.getMainLooper()) { "Layout must run on the engine worker" }
        return textMeasurer.measure(json, w, wm, h, hm)
    }
    @Suppress("unused")
    private fun commit(sequence: Long, snapshot: ByteArray, error: ByteArray) {
        ui()
        if (handle == 0L || sequence <= committed) return
        committed = sequence
        try {
            if (!snapshotCompatibility) {
                onBatch?.invoke(JSONArray(snapshot.toString(Charsets.UTF_8)))
                if (error.isNotEmpty()) operation(sequence, error)
                return
            }
            val value = JSONObject(snapshot.toString(Charsets.UTF_8))
            if (value.has("error")) onError?.invoke(value.getString("error")) else onSnapshot?.invoke(value)
            // Operation errors arrive independently, even when a visual commit is coalesced.
        } catch (failure: Exception) {
            // A host/factory failure may have partially applied the batch.
            // Stop this stream; do not silently continue dependent deltas.
            if (!snapshotCompatibility) {
                val report = onError
                close()
                report?.invoke(failure.toString())
            } else onError?.invoke(failure.toString())
        }
    }
    @Suppress("unused")
    private fun operation(sequence: Long, error: ByteArray) {
        ui()
        if (handle != 0L && error.isNotEmpty()) {
            val text = error.toString(Charsets.UTF_8)
            onError?.invoke(runCatching { JSONObject(text).getString("error") }.getOrDefault(text))
        }
    }
    fun load(json: ByteArray, width: Float) { alive(); load(handle, json, width) }
    fun registerComponent(manifest: String) { alive(); registerComponent(handle, manifest.toByteArray()) }
    fun dispatch(event: String, payload: String = "{}") { alive(); dispatch(handle, event.toByteArray(), payload.toByteArray()) }
    fun updateData(json: String) { alive(); update(handle, json.toByteArray()) }
    fun resize(width: Float) { alive(); resize(handle, width) }
    override fun close() {
        ui()
        val old = handle
        handle = 0L; onSnapshot = null; onBatch = null; onError = null
        if (old != 0L) destroy(old)
    }
}
