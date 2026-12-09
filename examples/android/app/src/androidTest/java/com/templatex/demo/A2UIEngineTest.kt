package com.templatex.demo

import android.graphics.drawable.Drawable
import android.widget.FrameLayout
import androidx.test.platform.app.InstrumentationRegistry
import com.templatex.android.TemplateA2UIEngine
import com.templatex.android.TemplateImageLoader
import com.templatex.android.TemplateImageLoadTask
import com.templatex.android.NativeRenderer
import com.templatex.android.TemplateEngine
import org.json.JSONObject
import org.junit.Assert.*
import org.junit.Test
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicReference

class A2UIEngineTest {
    private val instrumentation = InstrumentationRegistry.getInstrumentation()
    private val create = """{"version":"v0.9.1","createSurface":{"surfaceId":"android","catalogId":"https://a2ui.org/specification/v0_9_1/catalogs/basic/catalog.json"}}"""
    private val components = """{"version":"v0.9.1","updateComponents":{"surfaceId":"android","components":[{"id":"root","component":"Column","children":["title","button"]},{"id":"title","component":"Text","text":{"path":"/title"}},{"id":"button","component":"Button","child":"label","action":{"event":{"name":"tap","context":{"count":{"path":"/count"}}}}},{"id":"label","component":"Text","text":"Tap"}]}}"""
    private fun data(title: String, count: Int) = """{"version":"v0.9.1","updateDataModel":{"surfaceId":"android","path":"/","value":{"title":"$title","count":$count}}}"""
    private val loader = object : TemplateImageLoader {
        override fun load(url: String, completion: (Drawable?) -> Unit): TemplateImageLoadTask = TemplateImageLoadTask {}
    }

    @Test fun reuseActionsDeleteResetAndClose() {
        lateinit var engine: TemplateA2UIEngine
        lateinit var host: FrameLayout
        var renderer: NativeRenderer? = null
        var runtime: TemplateEngine? = null
        var complete = CountDownLatch(1)
        val failure = AtomicReference<String>()
        var action: JSONObject? = null
        instrumentation.runOnMainSync {
            host = FrameLayout(instrumentation.targetContext)
            engine = TemplateA2UIEngine(instrumentation.targetContext)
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

    @Test fun styledCatalogKeepsNestedCardShadowsAndRestoresBackground() {
        lateinit var engine: TemplateA2UIEngine
        var renderer: NativeRenderer? = null
        var complete = CountDownLatch(1)
        val failure = AtomicReference<String>()
        instrumentation.runOnMainSync {
            engine = TemplateA2UIEngine(instrumentation.targetContext)
            val host = FrameLayout(instrumentation.targetContext).apply { clipChildren = false; clipToPadding = false }
            engine.onError = { failure.set(it); complete.countDown() }
            engine.onBatch = { runtime, batch ->
                if (renderer == null) renderer = NativeRenderer(host, runtime, loader, engine::dispatch)
                renderer!!.apply(batch); complete.countDown()
            }
        }
        fun submit(block: () -> Unit) {
            complete = CountDownLatch(1)
            instrumentation.runOnMainSync(block)
            assertTrue(complete.await(5, TimeUnit.SECONDS)); assertNull(failure.get())
        }
        try {
            submit {
                engine.applyMessage(create.replace("https://a2ui.org/specification/v0_9_1/catalogs/basic/catalog.json", "urn:templatex:a2ui:catalog:styled:v1"))
                engine.applyMessage("""{"version":"v0.9.1","updateComponents":{"surfaceId":"android","components":[{"id":"root","component":"Column","children":["outer"]},{"id":"outer","component":"Card","child":"inner"},{"id":"inner","component":"Card","child":"text","backgroundColor":"#245D4C"},{"id":"text","component":"Text","text":"Color","color":"#FFFFFF"}]}}""")
            }
            var original: com.templatex.android.NativeCardView? = null
            instrumentation.runOnMainSync {
                val outer = renderer!!.viewForId("outer") as com.templatex.android.NativeCardView
                original = renderer!!.viewForId("inner") as com.templatex.android.NativeCardView
                assertFalse(outer.contentView.clipsContent)
                assertFalse(original!!.contentView.clipsContent)
                val background = original!!.contentView.background as android.graphics.drawable.GradientDrawable
                assertEquals(android.graphics.Color.rgb(0x24, 0x5d, 0x4c), background.color!!.defaultColor)
            }
            submit { engine.applyMessage("""{"version":"v0.9.1","updateComponents":{"surfaceId":"android","components":[{"id":"inner","component":"Card","child":"text"}]}}""") }
            instrumentation.runOnMainSync {
                assertSame(original, renderer!!.viewForId("inner"))
                val background = original!!.contentView.background as android.graphics.drawable.GradientDrawable
                assertEquals(android.graphics.Color.WHITE, background.color!!.defaultColor)
            }
        } finally { instrumentation.runOnMainSync { engine.close(); renderer?.close() } }
    }

    @Test fun listsScrollBothAxesAndRetainActionsAfterUpdate() {
        lateinit var engine: TemplateA2UIEngine
        lateinit var host: FrameLayout
        var renderer: NativeRenderer? = null
        var complete = CountDownLatch(1)
        val failure = AtomicReference<String>()
        var action: JSONObject? = null
        val density = instrumentation.targetContext.resources.displayMetrics.density
        instrumentation.runOnMainSync {
            host = FrameLayout(instrumentation.targetContext)
            engine = TemplateA2UIEngine(instrumentation.targetContext)
            engine.onError = { failure.set(it); complete.countDown() }
            engine.onAction = { action = JSONObject(it).getJSONObject("action") }
            engine.onBatch = { runtime, batch ->
                if (renderer == null) renderer = NativeRenderer(host, runtime, loader, engine::dispatch)
                renderer!!.apply(batch)
                host.measure(android.view.View.MeasureSpec.makeMeasureSpec((300 * density).toInt(), android.view.View.MeasureSpec.EXACTLY),
                    android.view.View.MeasureSpec.makeMeasureSpec((900 * density).toInt(), android.view.View.MeasureSpec.EXACTLY))
                host.layout(0, 0, host.measuredWidth, host.measuredHeight)
                complete.countDown()
            }
        }
        fun submit(block: () -> Unit) {
            complete = CountDownLatch(1)
            instrumentation.runOnMainSync(block)
            assertTrue(complete.await(5, TimeUnit.SECONDS)); assertNull(failure.get())
        }
        var original: android.view.View? = null
        try {
            submit {
                val messages = org.json.JSONArray(instrumentation.targetContext.assets.open("a2ui-list.json").bufferedReader().use { it.readText() })
                for (i in 0 until messages.length()) engine.applyMessage(messages.getJSONObject(i).toString(), 300f)
            }
            instrumentation.runOnMainSync {
                original = renderer!!.viewForId("horizontal")!!
                val horizontal = (original as android.view.ViewGroup).getChildAt(0) as android.widget.HorizontalScrollView
                val vertical = (renderer!!.viewForId("vertical") as android.view.ViewGroup).getChildAt(0) as android.widget.ScrollView
                assertTrue(horizontal.getChildAt(0).width > horizontal.width + 300 * density)
                assertEquals((420 * density).toDouble(), vertical.height.toDouble(), 1.0)
                horizontal.scrollTo(horizontal.getChildAt(0).width, 0)
                vertical.scrollTo(0, vertical.getChildAt(0).height)
                assertTrue(horizontal.scrollX > 300 * density)
                assertTrue(vertical.scrollY > 100 * density)
                renderer!!.viewForId("button4")!!.performClick()
                assertEquals(4, action!!.getJSONObject("context").getInt("index"))
            }
            submit { engine.applyMessage("""{"version":"v0.9.1","updateDataModel":{"surfaceId":"scroll-list","path":"/items","value":[{"title":"Only item"}]}}""") }
            instrumentation.runOnMainSync {
                assertSame(original, renderer!!.viewForId("horizontal"))
                val vertical = (renderer!!.viewForId("vertical") as android.view.ViewGroup).getChildAt(0) as android.widget.ScrollView
                assertTrue(vertical.height < 100 * density)
                assertEquals(0, vertical.scrollY)
            }
        } finally { instrumentation.runOnMainSync { engine.close(); renderer?.close() } }
    }

    @Test fun consumerFailureClosesA2UIEntry() {
        val failed = CountDownLatch(1)
        lateinit var engine: TemplateA2UIEngine
        instrumentation.runOnMainSync {
            engine = TemplateA2UIEngine(instrumentation.targetContext)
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
