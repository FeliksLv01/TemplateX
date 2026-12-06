package com.templatex.android

import android.os.Handler
import android.os.Looper
import java.util.concurrent.Executors

/** View-free preparation. Submit on the main thread; completion also runs there. */
object TXTemplatePrefetcher {
    sealed class Request(val key: String, val width: Float, val initialListCount: Int) {
        class Json(key: String, val json: String, width: Float, initialListCount: Int = 16) :
            Request(key, width, initialListCount)
        class Binary(key: String, val txbBytes: ByteArray, val dataJson: String, width: Float, initialListCount: Int = 16) :
            Request(key, width, initialListCount)
    }

    private val worker = Executors.newSingleThreadExecutor { task -> Thread(task, "TemplateX-prefetch") }
    private val main = Handler(Looper.getMainLooper())

    fun prefetch(key: String, json: String, width: Float, completion: ((Boolean) -> Unit)? = null) =
        prefetch(listOf(Request.Json(key, json, width))) { completion?.invoke(it.first()) }

    fun prefetch(key: String, txbBytes: ByteArray, dataJson: String, width: Float, completion: ((Boolean) -> Unit)? = null) =
        prefetch(listOf(Request.Binary(key, txbBytes, dataJson, width))) { completion?.invoke(it.first()) }

    fun prefetch(requests: List<Request>, completion: ((List<Boolean>) -> Unit)? = null) {
        check(Looper.myLooper() == Looper.getMainLooper())
        val results = MutableList(requests.size) { false }
        val theme = TXConfiguration.themeJSON.toByteArray()
        val work = requests.take(20).mapIndexedNotNull { index, request ->
            if (request.initialListCount < 0 || request.key.isEmpty()) return@mapIndexedNotNull null
            val key = request.key.toByteArray()
            val input = when (request) {
                is Request.Json -> request.json.toByteArray()
                is Request.Binary -> request.txbBytes.copyOf()
            }
            val data = (request as? Request.Binary)?.dataJson?.toByteArray()
            val ticket = TXTemplateEngine.reservePrefetch(key)
            val prepare: () -> Unit = {
                results[index] = TXTemplateEngine.preparePrefetch(key, ticket, input, data,
                    request.width, request.initialListCount, theme)
            }
            prepare
        }
        worker.execute {
            work.forEach { it() }
            if (completion != null) main.post { completion(results) }
        }
    }

    fun cancel(key: String) = TXTemplateEngine.cancelPrefetch(key.toByteArray())
    fun clear() = TXTemplateEngine.clearPrefetch()
}
