package com.templatex.demo

import android.graphics.drawable.Drawable
import android.widget.FrameLayout
import androidx.test.platform.app.InstrumentationRegistry
import com.templatex.android.A2UIRuntime
import com.templatex.android.ImageLoader
import com.templatex.android.ImageLoadTask
import com.templatex.android.NativeRenderer
import com.templatex.android.Runtime
import org.json.JSONObject
import org.junit.Assert.*
import org.junit.Test
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicReference

class A2UIRuntimeTest {
    private val instrumentation = InstrumentationRegistry.getInstrumentation()
    private val create = """{"version":"v0.9.1","createSurface":{"surfaceId":"android","catalogId":"https://a2ui.org/specification/v0_9_1/catalogs/basic/catalog.json"}}"""
    private val components = """{"version":"v0.9.1","updateComponents":{"surfaceId":"android","components":[{"id":"root","component":"Column","children":["title","button"]},{"id":"title","component":"Text","text":{"path":"/title"}},{"id":"button","component":"Button","child":"label","action":{"event":{"name":"tap","context":{"count":{"path":"/count"}}}}},{"id":"label","component":"Text","text":"Tap"}]}}"""
    private fun data(title: String, count: Int) = """{"version":"v0.9.1","updateDataModel":{"surfaceId":"android","path":"/","value":{"title":"$title","count":$count}}}"""
    private val loader = object : ImageLoader {
        override fun load(url: String, completion: (Drawable?) -> Unit): ImageLoadTask = ImageLoadTask {}
    }

    @Test fun reuseActionsDeleteResetAndClose() {
        lateinit var engine: A2UIRuntime
        lateinit var host: FrameLayout
        var renderer: NativeRenderer? = null
        var runtime: Runtime? = null
        var complete = CountDownLatch(1)
        val failure = AtomicReference<String>()
        var action: JSONObject? = null
        instrumentation.runOnMainSync {
            host = FrameLayout(instrumentation.targetContext)
            engine = A2UIRuntime(instrumentation.targetContext)
            engine.onError = { failure.set(it); complete.countDown() }
            engine.onAction = { action = JSONObject(it).getJSONObject("action") }
            engine.onDeleted = { renderer?.close(); renderer = null; runtime = null }
            engine.onBatch = { next, batch ->
                if (runtime !== next) {
                    renderer?.close(); runtime = next
                    renderer = NativeRenderer(host, next, loader, engine::dispatch)
                }
                renderer!!.apply(batch); complete.countDown()
            }
        }
        fun submit(block: () -> Unit) {
            complete = CountDownLatch(1)
            instrumentation.runOnMainSync(block)
            assertTrue(complete.await(5, TimeUnit.SECONDS)); assertNull(failure.get())
        }
        fun mount() { engine.applyMessage(create); engine.applyMessage(data("initial", 1)); engine.applyMessage(components) }
        try {
            submit(::mount)
            lateinit var original: android.view.View
            lateinit var oldButton: android.view.View
            instrumentation.runOnMainSync {
                original = renderer!!.viewForId("title")!!
                oldButton = renderer!!.viewForId("button")!!
            }
            submit { engine.applyMessage(data("updated", 2)) }
            instrumentation.runOnMainSync {
                assertSame(original, renderer!!.viewForId("title"))
                assertEquals("updated", original.contentDescription.toString())
                oldButton.performClick()
                assertEquals(2, action!!.getJSONObject("context").getInt("count"))
                assertTrue(action!!.has("timestamp"))
                try { engine.applyMessage("{"); fail("invalid input accepted") } catch (_: Exception) {}
                assertEquals("updated", original.contentDescription.toString())
                engine.applyMessage("""{"version":"v0.9.1","deleteSurface":{"surfaceId":"android"}}""")
                assertEquals(0, host.childCount)
                action = null; oldButton.performClick(); assertNull(action)
            }
            submit(::mount)
            instrumentation.runOnMainSync { assertNotSame(original, renderer!!.viewForId("title")) }
            instrumentation.runOnMainSync { engine.reset(); assertEquals(0, host.childCount) }
            submit(::mount)
            val unexpected = CountDownLatch(1)
            instrumentation.runOnMainSync {
                engine.onBatch = { _, _ -> unexpected.countDown() }
                engine.applyMessage(data("queued", 3))
                engine.close(); renderer?.close()
                try { engine.applyMessage(create); fail("closed input accepted") } catch (_: IllegalStateException) {}
            }
            assertFalse(unexpected.await(300, TimeUnit.MILLISECONDS))
        } finally { instrumentation.runOnMainSync { engine.close(); renderer?.close() } }
    }

    @Test fun consumerFailureClosesA2UIEntry() {
        val failed = CountDownLatch(1)
        lateinit var engine: A2UIRuntime
        instrumentation.runOnMainSync {
            engine = A2UIRuntime(instrumentation.targetContext)
            engine.onError = { failed.countDown() }
            engine.onBatch = { _, _ -> error("host renderer failed") }
            engine.applyMessage(create); engine.applyMessage(data("initial", 1)); engine.applyMessage(components)
        }
        try {
            assertTrue(failed.await(5, TimeUnit.SECONDS))
            instrumentation.runOnMainSync {
                try { engine.applyMessage(data("later", 2)); fail("closed input accepted") } catch (_: IllegalStateException) {}
            }
        } finally { instrumentation.runOnMainSync { engine.close() } }
    }
}
