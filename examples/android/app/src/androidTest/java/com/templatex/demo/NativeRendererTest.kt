package com.templatex.demo

import android.content.Intent
import android.graphics.drawable.Drawable
import android.graphics.drawable.ColorDrawable
import android.graphics.Rect
import android.os.SystemClock
import android.view.MotionEvent
import android.view.View
import android.view.ViewGroup
import android.widget.FrameLayout
import androidx.test.platform.app.InstrumentationRegistry
import com.templatex.android.ImageLoader
import com.templatex.android.ImageLoadTask
import com.templatex.android.NativeComponentRegistry
import com.templatex.android.NativeRenderer
import com.templatex.android.Runtime
import org.json.JSONArray
import org.junit.Assert.*
import org.junit.Test
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicReference

class NativeRendererTest {
    @Test fun displayNoneHidesMountAndRestoresRetainedSubtree() {
        val instrumentation = InstrumentationRegistry.getInstrumentation()
        instrumentation.runOnMainSync {
            val runtime = Runtime(instrumentation.targetContext)
            val renderer = NativeRenderer(FrameLayout(instrumentation.targetContext), runtime, object : ImageLoader {
                override fun load(url: String, completion: (Drawable?) -> Unit): ImageLoadTask? = null
            })
            try {
                renderer.apply(JSONArray("""[
                    {"op":"create","id":"root","type":"View"},
                    {"op":"create","id":"child","type":"Button"},
                    {"op":"root","id":"root"},
                    {"op":"insert","parent":"root","child":"child","index":0}
                ]"""))
                val root = renderer.viewForId("root")!!
                val child = renderer.viewForId("child")!!
                val mount = root.parent as View
                renderer.apply(JSONArray("""[{"op":"property","remove":false,"id":"root","domain":"style","name":"display","value":"none"}]"""))
                assertEquals(View.GONE, mount.visibility)
                renderer.apply(JSONArray("""[{"op":"property","remove":false,"id":"child","domain":"props","name":"text","value":"updated while hidden"}]"""))
                renderer.apply(JSONArray("""[{"op":"property","remove":true,"id":"root","domain":"style","name":"display"}]"""))
                assertEquals(View.VISIBLE, mount.visibility)
                assertSame(root, renderer.viewForId("root"))
                assertSame(child, renderer.viewForId("child"))
                assertEquals("updated while hidden", (child as android.widget.Button).text.toString())
            } finally { renderer.close(); runtime.close() }
        }
    }

    @Test fun opacityAndAlphaColorRemainIndependentAndReset() {
        val instrumentation = InstrumentationRegistry.getInstrumentation()
        instrumentation.runOnMainSync {
            val runtime = Runtime(instrumentation.targetContext)
            val renderer = NativeRenderer(FrameLayout(instrumentation.targetContext), runtime, object : ImageLoader {
                override fun load(url: String, completion: (Drawable?) -> Unit): ImageLoadTask? = null
            })
            try {
                renderer.apply(JSONArray("""[
                    {"op":"create","id":"layer","type":"View"},
                    {"op":"property","remove":false,"id":"layer","domain":"style","name":"backgroundColor","value":"#FFFFFF80"},
                    {"op":"property","remove":false,"id":"layer","domain":"style","name":"opacity","value":0.4},
                    {"op":"root","id":"layer"},
                    {"op":"layout","id":"layer","x":40,"y":10,"width":140,"height":80}
                ]"""))
                val view = renderer.viewForId("layer")!!
                val mount = view.parent as View
                assertEquals(0.4f, mount.alpha, 0.0001f)
                val background = view.background as android.graphics.drawable.GradientDrawable
                assertEquals(128, android.graphics.Color.alpha(background.color!!.defaultColor))
                renderer.apply(JSONArray("""[{"op":"property","remove":false,"id":"layer","domain":"style","name":"opacity","value":0.8}]"""))
                assertSame(view, renderer.viewForId("layer"))
                assertEquals(0.8f, mount.alpha, 0.0001f)
                renderer.apply(JSONArray("""[{"op":"property","remove":true,"id":"layer","domain":"style","name":"opacity"}]"""))
                assertEquals(1f, mount.alpha, 0.0001f)
            } finally { renderer.close(); runtime.close() }
        }
    }

    private val instrumentation = InstrumentationRegistry.getInstrumentation()
    private val loader = object : ImageLoader {
        override fun load(url: String, completion: (Drawable?) -> Unit): ImageLoadTask? = null
    }

    @Test fun nestedPressDoesNotLeakToAncestorsOrSibling() {
        lateinit var runtime: Runtime
        lateinit var renderer: NativeRenderer
        val failure = AtomicReference<String>()
        val document = instrumentation.targetContext.assets.open("nested-events.json").use { it.readBytes() }
        instrumentation.runOnMainSync {
            runtime = Runtime(instrumentation.targetContext)
            renderer = NativeRenderer(FrameLayout(instrumentation.targetContext), runtime, loader)
            runtime.onError = { failure.set(it) }
        }
        fun submit(action: () -> Unit) {
            val complete = CountDownLatch(1)
            instrumentation.runOnMainSync {
                runtime.onBatch = { batch ->
                    try { renderer.apply(batch) } catch (error: Throwable) { failure.set(error.toString()) }
                    complete.countDown()
                }
                action()
            }
            assertTrue("batch timeout: ${failure.get()}", complete.await(10, TimeUnit.SECONDS))
            assertNull(failure.get())
        }
        fun label(id: String): String {
            var value = ""
            instrumentation.runOnMainSync { value = renderer.viewForId(id)!!.contentDescription.toString() }
            return value
        }
        try {
            submit { runtime.load(document, 300f) }
            submit { assertTrue(renderer.viewForId("inner-button")!!.performClick()) }
            assertEquals("yes", label("button-label")); assertEquals("yes", label("capture-label"))
            for (id in listOf("root-label", "first-label", "middle-label", "image-label", "second-label"))
                assertEquals("$id received intercepted click", "no", label(id))
            submit { runtime.load(document, 300f) }
            submit { assertTrue(renderer.viewForId("inner-image")!!.performClick()) }
            for (id in listOf("root-label", "capture-label", "first-label", "middle-label", "image-label"))
                assertEquals("$id missed image click", "yes", label(id))
            assertEquals("no", label("button-label")); assertEquals("no", label("second-label"))
            submit { runtime.load(document, 300f) }
            submit { assertTrue(renderer.viewForId("second")!!.performClick()) }
            assertEquals("yes", label("second-label")); assertEquals("yes", label("root-label"))
            for (id in listOf("first-label", "middle-label", "button-label", "image-label"))
                assertEquals("$id received sibling click", "no", label(id))
        } finally { instrumentation.runOnMainSync { runtime.close(); renderer.close() } }
    }

    @Test fun overlappingSiblingReceivesOnlyItsOwnCoordinateTap() {
        lateinit var runtime: Runtime
        lateinit var renderer: NativeRenderer
        lateinit var host: FrameLayout
        val failure = AtomicReference<String>()
        val document = instrumentation.targetContext.assets.open("nested-events.json").use { it.readBytes() }
        val activity = instrumentation.startActivitySync(
            Intent(instrumentation.targetContext, MainActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)) as MainActivity
        instrumentation.runOnMainSync {
            host = FrameLayout(activity)
            activity.setContentView(host)
            runtime = Runtime(activity)
            renderer = NativeRenderer(host, runtime, loader)
            runtime.onError = { failure.set(it) }
        }
        fun submit(action: () -> Unit) {
            val complete = CountDownLatch(1)
            instrumentation.runOnMainSync {
                runtime.onBatch = { batch ->
                    try { renderer.apply(batch) } catch (error: Throwable) { failure.set(error.toString()) }
                    complete.countDown()
                }
                action()
            }
            assertTrue("batch timeout: ${failure.get()}", complete.await(10, TimeUnit.SECONDS))
            assertNull(failure.get())
        }
        fun label(id: String): String {
            var value = ""
            instrumentation.runOnMainSync { value = renderer.viewForId(id)!!.contentDescription.toString() }
            return value
        }
        lateinit var buttonRect: Rect
        fun tap(expected: String, x: Float, y: Float) {
            var touched = ""
            renderer.viewForId("inner-button")!!.setOnTouchListener { _, event ->
                if (event.actionMasked == MotionEvent.ACTION_DOWN) touched = "inner-button"
                false
            }
            renderer.viewForId("second")!!.setOnTouchListener { _, event ->
                if (event.actionMasked == MotionEvent.ACTION_DOWN) touched = "second"
                false
            }
            val time = SystemClock.uptimeMillis()
            val down = MotionEvent.obtain(time, time, MotionEvent.ACTION_DOWN, x, y, 0)
            val up = MotionEvent.obtain(time, time + 30, MotionEvent.ACTION_UP, x, y, 0)
            try {
                assertTrue(host.dispatchTouchEvent(down))
                assertTrue(host.dispatchTouchEvent(up))
            } finally { down.recycle(); up.recycle() }
            assertEquals("Wrong touch target at ($x, $y); button=$buttonRect", expected, touched)
        }
        try {
            submit { runtime.load(document, 300f) }
            instrumentation.runOnMainSync {
                val root = renderer.viewForId("root") as ViewGroup
                val button = renderer.viewForId("inner-button")!!
                host.measure(View.MeasureSpec.makeMeasureSpec(root.layoutParams.width, View.MeasureSpec.EXACTLY),
                    View.MeasureSpec.makeMeasureSpec(root.layoutParams.height, View.MeasureSpec.EXACTLY))
                host.layout(0, 0, host.measuredWidth, host.measuredHeight)
                buttonRect = Rect(0, 0, button.width, button.height)
                root.offsetDescendantRectToMyCoords(button, buttonRect)
                assertTrue(buttonRect.width() > 40)
                val sibling = renderer.viewForId("second")!!
                (sibling.parent as View).layout(buttonRect.centerX(), buttonRect.top, buttonRect.right, buttonRect.bottom)
            }
            submit { tap("inner-button", buttonRect.left + 10f, buttonRect.exactCenterY()) }
            assertEquals("yes", label("button-label"))
            assertEquals("yes", label("capture-label"))
            for (id in listOf("root-label", "first-label", "middle-label", "second-label"))
                assertEquals("$id received exposed button click", "no", label(id))
            submit { runtime.load(document, 300f) }
            instrumentation.runOnMainSync {
                val root = renderer.viewForId("root") as ViewGroup
                val button = renderer.viewForId("inner-button")!!
                host.measure(View.MeasureSpec.makeMeasureSpec(root.layoutParams.width, View.MeasureSpec.EXACTLY),
                    View.MeasureSpec.makeMeasureSpec(root.layoutParams.height, View.MeasureSpec.EXACTLY))
                host.layout(0, 0, host.measuredWidth, host.measuredHeight)
                buttonRect = Rect(0, 0, button.width, button.height)
                root.offsetDescendantRectToMyCoords(button, buttonRect)
                (renderer.viewForId("second")!!.parent as View).layout(buttonRect.centerX(), buttonRect.top, buttonRect.right, buttonRect.bottom)
            }
            submit { tap("second", buttonRect.right - 10f, buttonRect.exactCenterY()) }
            assertEquals("yes", label("second-label"))
            assertEquals("yes", label("root-label"))
            assertEquals("yes", label("capture-label"))
            for (id in listOf("first-label", "middle-label", "button-label", "image-label"))
                assertEquals("$id received overlapping sibling click", "no", label(id))
        } finally { instrumentation.runOnMainSync { runtime.close(); renderer.close(); activity.finish() } }
    }

    @Test fun imageLoadAndErrorEventsIgnoreStaleCompletions() {
        lateinit var runtime: Runtime
        lateinit var renderer: NativeRenderer
        val failure = AtomicReference<String>()
        val completions = mutableListOf<(Drawable?) -> Unit>()
        val imageLoader = object : ImageLoader {
            override fun load(url: String, completion: (Drawable?) -> Unit): ImageLoadTask {
                completions.add(completion)
                return ImageLoadTask {}
            }
        }
        instrumentation.runOnMainSync {
            runtime = Runtime(instrumentation.targetContext)
            renderer = NativeRenderer(FrameLayout(instrumentation.targetContext), runtime, imageLoader)
            runtime.onError = { failure.set(it) }
        }
        fun submit(action: () -> Unit) {
            val complete = CountDownLatch(1)
            instrumentation.runOnMainSync {
                runtime.onBatch = { batch ->
                    try { renderer.apply(batch) } catch (error: Throwable) { failure.set(error.toString()) }
                    complete.countDown()
                }
                action()
            }
            assertTrue("batch timeout: ${failure.get()}", complete.await(10, TimeUnit.SECONDS))
            assertNull(failure.get())
        }
        fun status(): String {
            var value = ""
            instrumentation.runOnMainSync { value = renderer.viewForId("status")!!.contentDescription.toString() }
            return value
        }
        val document = """{"template":{"root":{"id":"root","type":"View","children":[{"id":"image","type":"Image","props":{"src":"${'$'}{data.url}"},"style":{"width":80,"height":60},"events":{"load":{"action":"set","params":{"status":"loaded"}},"error":{"action":"set","params":{"status":"failed"}}}},{"id":"status","type":"Text","props":{"text":"${'$'}{data.status}"}}]}},"data":{"url":"https://example.com/a.png","status":"pending"}}"""
        try {
            submit { runtime.load(document.toByteArray(), 300f) }
            assertEquals(1, completions.size)
            submit { completions[0](ColorDrawable(0xff123456.toInt())) }
            assertEquals("loaded", status())
            submit { runtime.updateData("""{"url":"https://example.com/b.png","status":"pending"}""") }
            assertEquals(2, completions.size)
            instrumentation.runOnMainSync { completions[0](null) }
            assertEquals("pending", status())
            submit { completions[1](null) }
            assertEquals("failed", status())
        } finally { instrumentation.runOnMainSync { runtime.close(); renderer.close() } }
    }

    @Test fun typedRuntimeRetainsHierarchyAndDispatchesCurrentEvent() {
        lateinit var runtime: Runtime
        lateinit var renderer: NativeRenderer
        lateinit var host: FrameLayout
        val failure = AtomicReference<String>()
        instrumentation.runOnMainSync {
            runtime = Runtime(instrumentation.targetContext)
            host = FrameLayout(instrumentation.targetContext).apply { layoutParams = FrameLayout.LayoutParams(300, 1) }
            renderer = NativeRenderer(host, runtime, loader)
            runtime.onSnapshot = { failure.set("typed runtime emitted a snapshot") }
            runtime.onError = { failure.set(it) }
        }
        fun submit(action: () -> Unit) {
            val complete = CountDownLatch(1)
            instrumentation.runOnMainSync {
                runtime.onBatch = { batch ->
                    try { renderer.apply(batch) } catch (error: Throwable) { failure.set(error.toString()) }
                    complete.countDown()
                }
                action()
            }
            assertTrue("batch timeout: ${failure.get()}", complete.await(10, TimeUnit.SECONDS))
            assertNull(failure.get())
        }
        val document = """{"template":{"root":{"id":"root","type":"Column","style":{"padding":10},"children":[
          {"id":"title","type":"Text","props":{"text":"${'$'}{data.title}"}},
          {"id":"button","type":"Button","props":{"text":"go"},"events":{"press":{"action":"set","params":{"title":"clicked"}}}},
          {"id":"list","type":"List","props":{"items":"${'$'}{data.items}"},"template":{"id":"label","type":"Text","props":{"text":"${'$'}{item.text}"}}}
        ]}},"data":{"title":"initial","items":[{"id":"a","text":"A"},{"id":"b","text":"B"}]}}"""
        try {
            submit { runtime.load(document.toByteArray(), 300f) }
            lateinit var first: View
            lateinit var second: View
            lateinit var oldButton: View
            instrumentation.runOnMainSync {
                first = renderer.viewForId("list/a/label")!!; second = renderer.viewForId("list/b/label")!!
                oldButton = renderer.viewForId("button")!!
                val list = renderer.viewForId("list") as ViewGroup
                assertSame(list, first.parent.parent); assertSame(first, (list.getChildAt(0) as ViewGroup).getChildAt(0))
                assertSame(renderer.viewForId("root"), list.parent.parent); assertSame(host, list.parent.parent.parent.parent)
            }
            submit { runtime.updateData("""{"items":[{"id":"b","text":"B"},{"id":"a","text":"A2"}]}""") }
            instrumentation.runOnMainSync {
                assertSame(first, renderer.viewForId("list/a/label")); assertSame(second, renderer.viewForId("list/b/label"))
                assertSame(second, ((renderer.viewForId("list") as ViewGroup).getChildAt(0) as ViewGroup).getChildAt(0))
                assertEquals("A2", first.contentDescription.toString())
            }
            submit { renderer.viewForId("button")!!.performClick() }
            instrumentation.runOnMainSync { assertEquals("clicked", renderer.viewForId("title")!!.contentDescription.toString()) }
            submit { runtime.updateData("""{"items":[{"id":"b","text":"B"}]}""") }
            instrumentation.runOnMainSync { assertNull(renderer.viewForId("list/a/label")); assertNull(first.parent) }
            submit { runtime.updateData("""{"items":[{"id":"a","text":"new"},{"id":"b","text":"B"}]}""") }
            instrumentation.runOnMainSync { assertNotSame(first, renderer.viewForId("list/a/label")); assertSame(second, renderer.viewForId("list/b/label")) }
            submit { runtime.load("""{"template":{"root":{"id":"root","type":"Text","props":{"text":"replacement"}}},"data":{}}""".toByteArray(), 300f) }
            instrumentation.runOnMainSync {
                assertEquals(1, host.childCount); assertSame(renderer.viewForId("root"), (host.getChildAt(0) as ViewGroup).getChildAt(0))
                assertNull(renderer.viewForId("list")); assertNull(second.parent)
            }
            submit { runtime.load(document.toByteArray(), 300f) }
            val stale = CountDownLatch(1)
            instrumentation.runOnMainSync {
                assertNotSame(oldButton, renderer.viewForId("button"))
                runtime.onBatch = { stale.countDown() }
                oldButton.performClick()
            }
            assertFalse("old View dispatched recreated handle", stale.await(300, TimeUnit.MILLISECONDS))
        } finally { instrumentation.runOnMainSync { runtime.close(); renderer.close(); assertEquals(0, host.childCount) } }
    }

    @Test fun customNullClearAndImageMoveLifetime() {
        instrumentation.runOnMainSync {
            val runtime = Runtime(instrumentation.targetContext)
            val host = FrameLayout(instrumentation.targetContext)
            var loads = 0; var cancellations = 0; var initialLabel = ""; var updatedLabel = ""
            val renderer = NativeRenderer(host, runtime, object : ImageLoader {
                override fun load(url: String, completion: (Drawable?) -> Unit): ImageLoadTask {
                    loads++; return ImageLoadTask { cancellations++ }
                }
            })
            runtime.components.registerCatalog("CatalogBadge", object : NativeComponentRegistry.CatalogFactory {
                override fun create(context: android.content.Context, props: com.templatex.android.TXCatalogProps): View {
                    initialLabel = (props as com.templatex.android.TXCatalogBadgeProps).label; return View(context)
                }
                override fun update(view: View, props: com.templatex.android.TXCatalogProps) {
                    updatedLabel = (props as com.templatex.android.TXCatalogBadgeProps).label
                }
            })
            runtime.components.registerCatalog("CatalogContainer", object : NativeComponentRegistry.CatalogFactory {
                override fun create(context: android.content.Context, props: com.templatex.android.TXCatalogProps): View = FrameLayout(context)
                override fun update(view: View, props: com.templatex.android.TXCatalogProps) {}
            })
            try {
                renderer.apply(JSONArray("""[
                  {"op":"create","id":"root","type":"CatalogContainer"},
                  {"op":"create","id":"image","type":"Image"},
                  {"op":"property","id":"image","domain":"props","name":"url","remove":false,"value":"https://example.test/image"},
                  {"op":"create","id":"badge","type":"CatalogBadge"},
                  {"op":"property","id":"badge","domain":"props","name":"label","remove":false,"value":"ready"},
                  {"op":"insert","parent":"root","child":"image","index":0},
                  {"op":"insert","parent":"root","child":"badge","index":1},
                  {"op":"root","id":"root"}
                ]"""))
                assertEquals("ready", initialLabel); assertEquals(1, loads)
                assertEquals(2, (renderer.viewForId("root") as FrameLayout).childCount)
                renderer.apply(JSONArray("""[{"op":"property","id":"badge","domain":"props","name":"label","remove":false,"value":"updated"}]"""))
                assertEquals("updated", updatedLabel)
                val image = renderer.viewForId("image")
                renderer.apply(JSONArray("""[
                  {"op":"remove","parent":"root","child":"image"},
                  {"op":"insert","parent":"root","child":"image","index":1},
                  {"op":"property","id":"badge","domain":"props","name":"label","remove":false,"value":null}
                ]"""))
                assertSame(image, renderer.viewForId("image")); assertEquals(1, loads); assertEquals(0, cancellations)
                assertTrue(renderer.resolvedNode("badge")!!.getJSONObject("props").isNull("label"))
                renderer.apply(JSONArray("""[
                  {"op":"property","id":"badge","domain":"props","name":"label","remove":true},
                  {"op":"remove","parent":"root","child":"image"},{"op":"delete","id":"image"}
                ]"""))
                assertFalse(renderer.resolvedNode("badge")!!.getJSONObject("props").has("label")); assertEquals(1, cancellations)
            } finally { runtime.close(); renderer.close() }
        }
    }
}
