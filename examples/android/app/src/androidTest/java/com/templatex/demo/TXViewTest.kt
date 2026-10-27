package com.templatex.demo

import android.graphics.drawable.Drawable
import android.view.View
import android.widget.FrameLayout
import android.widget.TextView
import androidx.test.platform.app.InstrumentationRegistry
import com.templatex.android.TXImageLoadTask
import com.templatex.android.TXImageLoader
import com.templatex.android.TXNativeComponentRegistry
import com.templatex.android.TXView
import org.json.JSONObject
import org.junit.Assert.*
import org.junit.Test
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicReference
import kotlin.math.roundToInt

class TXViewTest {
    private val instrumentation = InstrumentationRegistry.getInstrumentation()
    private val context get() = instrumentation.targetContext
    private val source = """{"template":{"root":{"id":"root","type":"Column","children":[
        {"id":"title","type":"Text","props":{"text":"${'$'}{data.title}"}},
        {"id":"action","type":"Button","props":{"text":"Change"},
         "events":{"press":{"action":"set","params":{"title":"Tapped"}}}}
    ]}},"data":{"title":"Initial"}}"""
    private val loader = object : TXImageLoader {
        override fun load(url: String, completion: (Drawable?) -> Unit): TXImageLoadTask? = null
    }
    private fun main(action: () -> Unit) = instrumentation.runOnMainSync(action)
    private fun layout(view: TXView, widthDp: Int) {
        val width = (widthDp * context.resources.displayMetrics.density).roundToInt()
        view.measure(View.MeasureSpec.makeMeasureSpec(width, View.MeasureSpec.EXACTLY),
            View.MeasureSpec.makeMeasureSpec(2000, View.MeasureSpec.AT_MOST))
        view.layout(0, 0, width, view.measuredHeight)
    }
    private fun committed(view: TXView, ready: () -> Boolean = { true }, action: () -> Unit) {
        val done = CountDownLatch(1)
        val failure = AtomicReference<String>()
        main {
            view.onError = { failure.set(it); done.countDown() }
            view.onRendered = { if (ready()) done.countDown() }
            action()
        }
        assertTrue("TXView timed out: ${failure.get()}", done.await(10, TimeUnit.SECONDS))
        main { view.onRendered = null }
        assertNull(failure.get())
    }

    @Test fun loadUpdateEventResizeAndWrapContentHeight() {
        lateinit var view: TXView
        main { view = TXView(context, loader); layout(view, 320) }
        try {
            committed(view) { view.loadTemplate(source) }
            lateinit var title: View
            main {
                title = view.viewForId("title")!!
                assertEquals("Initial", title.contentDescription.toString())
                layout(view, 320)
                assertEquals((view.renderedSize.height * context.resources.displayMetrics.density).roundToInt(), view.measuredHeight)
            }
            committed(view) { view.updateData("""{"title":"Updated"}""") }
            main { assertSame(title, view.viewForId("title")); assertEquals("Updated", title.contentDescription.toString()) }
            committed(view) { view.viewForId("action")!!.performClick() }
            main { assertEquals("Tapped", title.contentDescription.toString()) }
            committed(view) { layout(view, 240) }
            main { assertEquals(240f, view.renderedSize.width, 0.51f); assertSame(title, view.viewForId("title")) }
        } finally { main { view.close() } }
    }

    @Test fun loadAndPatchesWaitForWidthAndCopyInput() {
        lateinit var view: TXView
        main { view = TXView(context, loader) }
        try {
            val input = source.toByteArray()
            main {
                view.loadTemplate(input)
                input.fill(0)
                view.updateData("""{"title":"Queued"}""")
                assertNull(view.viewForId("title"))
            }
            committed(view, { view.viewForId("title")?.contentDescription == "Queued" }) { layout(view, 300) }
            main { assertEquals("Queued", view.viewForId("title")!!.contentDescription.toString()) }
        } finally { main { view.close() } }
    }

    @Test fun reparentPreservesCustomComponentAndClosedViewRejectsRegistration() {
        lateinit var view: TXView
        lateinit var first: FrameLayout
        lateinit var second: FrameLayout
        val factory = object : TXNativeComponentRegistry.Factory {
            override fun create(context: android.content.Context, node: JSONObject): View = TextView(context)
            override fun update(view: View, node: JSONObject) { view.contentDescription = node.getJSONObject("props").getString("label") }
        }
        main {
            view = TXView(context, loader)
            first = FrameLayout(context); second = FrameLayout(context)
            first.addView(view); layout(view, 300)
            view.registerComponent("""{"name":"ExampleBadge","props":{"label":"string"}}""", factory)
        }
        try {
            committed(view) { view.loadTemplate("""{"template":{"root":{"id":"badge","type":"ExampleBadge","style":{"height":24},"props":{"label":"${'$'}{data.label}"}}},"data":{"label":"Before"}}""") }
            lateinit var badge: View
            main { badge = view.viewForId("badge")!!; first.removeView(view); second.addView(view); assertFalse(view.isClosed) }
            committed(view) { view.updateData("""{"label":"After"}""") }
            main {
                assertSame(badge, view.viewForId("badge")); assertEquals("After", badge.contentDescription.toString())
                view.close()
                assertTrue(runCatching { view.registerComponent("""{"name":"Other"}""", factory) }.exceptionOrNull() is IllegalStateException)
            }
        } finally { main { view.close() } }
    }

    @Test fun closeDuringCallbackIsTerminalAndIdempotent() {
        lateinit var view: TXView
        val done = CountDownLatch(1)
        main {
            view = TXView(context, loader); layout(view, 300)
            view.onRendered = { view.close(); done.countDown() }
            view.loadTemplate(source)
        }
        try {
            assertTrue(done.await(10, TimeUnit.SECONDS))
            main {
                assertTrue(view.isClosed); assertNull(view.viewForId("title"))
                assertEquals(0f, view.renderedSize.height, 0f)
                view.loadTemplate(source); view.updateData("{}"); view.close()
                layout(view, 300); assertEquals(0, view.measuredHeight)
            }
        } finally { main { view.close() } }
    }

    @Test fun consumerFailureClosesEngineAndRenderer() {
        lateinit var view: TXView
        val done = CountDownLatch(1)
        val failure = AtomicReference<String>()
        main {
            view = TXView(context, loader); layout(view, 300)
            view.onRendered = { error("Example consumer failed") }
            view.onError = { failure.set(it); done.countDown() }
            view.loadTemplate(source)
        }
        try {
            assertTrue(done.await(10, TimeUnit.SECONDS))
            assertTrue(failure.get().contains("Example consumer failed"))
            main {
                assertTrue(view.isClosed)
                assertNull(view.viewForId("title"))
                assertEquals(0f, view.renderedSize.height, 0f)
            }
        } finally { main { view.close() } }
    }

    @Test fun closeCancelsImageAndIgnoresLateCompletion() {
        lateinit var view: TXView
        var cancelled = false
        var completion: ((Drawable?) -> Unit)? = null
        val imageLoader = object : TXImageLoader {
            override fun load(url: String, callback: (Drawable?) -> Unit): TXImageLoadTask {
                completion = callback
                return TXImageLoadTask { cancelled = true }
            }
        }
        main { view = TXView(context, imageLoader); layout(view, 300) }
        try {
            committed(view) { view.loadTemplate("""{"template":{"root":{"id":"image","type":"Image","props":{"src":"https://example.com/image.png"},"style":{"height":40}}},"data":{}}""") }
            main {
                assertNotNull(completion)
                view.close(); assertTrue(cancelled)
                completion!!(android.graphics.drawable.ColorDrawable(android.graphics.Color.RED))
                assertNull(view.viewForId("image"))
            }
        } finally { main { view.close() } }
    }
}
