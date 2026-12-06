package com.templatex.android

import android.widget.FrameLayout
import android.graphics.drawable.Drawable
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.Assert.*
import org.junit.Test
import java.util.Base64
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit

class TXPrefetchTest {
    private val instrument = InstrumentationRegistry.getInstrumentation()
    private val json = """{"template":{"root":{"id":"label","type":"Text","props":{"text":"fixture"}}},"data":{}}"""
    // templatex_compiler output for Text(label, text = ${data.title}).
    private val binary = Base64.getDecoder().decode(
        "VFhCMQEAAAD7r+ZOrQAAAAYBRwAAABEAAAACWAAAACYAAAADfgAAAAAAAAAEfgAAAAgAAAAFhgAAACYAAAAHrAAAAAEAAAABAAAA" +
        "AAAAAAUAAABsYWJlbAEAAAAAAAAA/////wMA/////wAAAAAAAAAAAAAAAAEAAAAAAAAABwAAAAAAAAAlAgEAAgEBAARkYXRhAAAB" +
        "AAMFdGl0bGUAAQsvZGF0YS90aXRsZQA=")
    private val data = """{"title":"binary 🪴"}"""

    private val loader = object : TXImageLoader {
        override fun load(url: String, completion: (Drawable?) -> Unit): TXImageLoadTask? = null
    }

    @Test fun mixedBatchLimitsAndSingleUseSynchronousMount() {
        val done = CountDownLatch(1)
        lateinit var flags: List<Boolean>
        val requests = List(21) { i ->
            if (i == 0) TXTemplatePrefetcher.Request.Binary("bin", binary, data, 320f)
            else TXTemplatePrefetcher.Request.Json("key$i", json, 320f)
        }
        try {
            instrument.runOnMainSync {
                TXTemplatePrefetcher.prefetch(requests) { flags = it; done.countDown() }
            }
            assertTrue(done.await(10, TimeUnit.SECONDS))
            assertEquals(List(20) { true } + false, flags)
            instrument.runOnMainSync {
                fun synchronous(load: (TXTemplateEngine) -> Unit): Boolean {
                    TXTemplateEngine(instrument.targetContext).use { engine ->
                        var ready = false
                        engine.onBatch = { ready = it.length() > 0 }
                        load(engine)
                        return ready
                    }
                }
                TXView(instrument.targetContext, loader).use { view ->
                    val width = (320 * view.resources.displayMetrics.density).toInt()
                    view.layout(0, 0, width, 500)
                    view.loadBinaryTemplate(binary, data, "bin")
                    assertEquals("binary 🪴", view.viewForId("label")?.contentDescription)
                    assertTrue(view.renderedSize.height > 0)
                }
                assertFalse(synchronous { it.loadBinaryTemplate(binary, data, 320f, "bin") })
                TXTemplatePrefetcher.cancel("key1")
                assertFalse(synchronous { it.loadTemplate(json, 320f, "key1") })
                assertTrue(synchronous { it.loadTemplate(json, 320f, "key2") })
                TXTemplatePrefetcher.clear()
                assertFalse(synchronous { it.loadTemplate(json, 320f, "key3") })
            }
        } finally { TXTemplatePrefetcher.clear() }
    }

    @Test fun rendererRebindsPooledTextWithoutStaleInteraction() {
        instrument.runOnMainSync {
            val host = FrameLayout(instrument.targetContext)
            TXTemplateEngine(host.context).use { engine ->
                TXNativeRenderer(host, engine, loader).use { renderer ->
                    fun apply(json: String) = renderer.apply(org.json.JSONArray(json))
                    fun text() = (host.getChildAt(0) as FrameLayout).getChildAt(0)
                    apply("""[{"op":"create","id":"a","type":"Text"},{"op":"root","id":"a"},
                        {"op":"property","domain":"props","name":"text","id":"a","remove":false,"value":"first"},
                        {"op":"event","id":"a","handle":"old"}]""")
                    val first = text()
                    assertTrue(first.isClickable)
                    apply("""[{"op":"root","id":""},{"op":"delete","id":"a"}]""")
                    assertNull(first.parent); assertNull(first.contentDescription); assertFalse(first.isClickable)
                    apply("""[{"op":"create","id":"b","type":"Text"},{"op":"root","id":"b"},
                        {"op":"property","domain":"props","name":"text","id":"b","remove":false,"value":"second"}]""")
                    assertSame(first, text())
                    assertEquals("second", first.contentDescription)
                    assertFalse(first.isClickable)
                }
            }
        }
    }
}
