package com.templatex.demo

import android.os.Looper
import android.content.Intent
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.Test
import org.junit.Assert.*
import com.templatex.android.TXTemplateEngine
import com.templatex.android.TXImageLoader
import com.templatex.android.TXImageLoadTask
import com.templatex.android.TXNativeImageView
import com.templatex.android.TXNativeCardView
import com.templatex.android.TXBorderDrawable
import com.templatex.android.TXGeneratedNodeProperties
import android.graphics.drawable.ColorDrawable
import android.graphics.drawable.Drawable
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicReference
import org.json.JSONObject
import kotlin.math.roundToInt

class TemplateEngineTest {
    private val instrumentation = InstrumentationRegistry.getInstrumentation()
    private fun findView(root: android.view.View, predicate: (android.view.View) -> Boolean): android.view.View? {
        if (predicate(root)) return root
        if (root is android.view.ViewGroup) for (index in 0 until root.childCount)
            findView(root.getChildAt(index), predicate)?.let { return it }
        return null
    }

    private fun awaitView(message: String = "view did not settle", condition: () -> Boolean) {
        val ready = CountDownLatch(1)
        val handler = android.os.Handler(Looper.getMainLooper())
        val deadline = android.os.SystemClock.uptimeMillis() + 5000
        val check = object : Runnable {
            override fun run() {
                if (condition()) ready.countDown()
                else if (android.os.SystemClock.uptimeMillis() < deadline) handler.postDelayed(this, 30)
            }
        }
        instrumentation.runOnMainSync { check.run() }
        assertTrue(message, ready.await(5, TimeUnit.SECONDS))
    }

    @Test fun testScrollRouteRetainsViewportAndScrollsBothAxes() {
        val intent = Intent(instrumentation.targetContext, MainActivity::class.java)
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK).putExtra("sample", "scroll.json")
        val activity = instrumentation.startActivitySync(intent)
        try {
            val root = activity.window.decorView
            awaitView {
                findView(root) { it is android.widget.ScrollView && (it.getChildAt(0)?.height ?: 0) > 2000 } != null &&
                    findView(root) { it is android.widget.HorizontalScrollView && (it.getChildAt(0)?.width ?: 0) > 1400 } != null
            }
            instrumentation.runOnMainSync {
                val vertical = findView(root) { it is android.widget.ScrollView } as android.widget.ScrollView
                val horizontal = findView(root) { it is android.widget.HorizontalScrollView } as android.widget.HorizontalScrollView
                assertEquals((260 * vertical.resources.displayMetrics.density).roundToInt(), vertical.height)
                vertical.scrollTo(0, vertical.getChildAt(0).height)
                horizontal.scrollTo(horizontal.getChildAt(0).width, 0)
            }
            awaitView {
                val vertical = findView(root) { it is android.widget.ScrollView } as android.widget.ScrollView
                val horizontal = findView(root) { it is android.widget.HorizontalScrollView } as android.widget.HorizontalScrollView
                vertical.scrollY > 1000 && horizontal.scrollX > 1000
            }
        } finally { instrumentation.runOnMainSync { activity.finish() } }
    }

    @Test fun testVariableListRetainsAnchorOnInsertReorderAndResize() {
        val intent = Intent(instrumentation.targetContext, MainActivity::class.java)
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK).putExtra("sample", "list-stress.json")
        val activity = instrumentation.startActivitySync(intent)
        try {
            val root = activity.window.decorView
            fun list() = findView(root) { it is androidx.recyclerview.widget.RecyclerView } as? androidx.recyclerview.widget.RecyclerView
            awaitView { list()?.adapter?.itemCount == 120 && (list()?.childCount ?: 0) > 0 }
            instrumentation.runOnMainSync { (list()!!.layoutManager as androidx.recyclerview.widget.LinearLayoutManager).scrollToPositionWithOffset(8, 0) }
            awaitView {
                val manager = list()!!.layoutManager as androidx.recyclerview.widget.LinearLayoutManager
                manager.findFirstVisibleItemPosition() == 8 && (manager.findViewByPosition(8)?.height ?: 0) > 100
            }
            var anchorId = 0L
            var distance = 0
            var oldHeight = 0
            instrumentation.runOnMainSync {
                val recycler = list()!!
                val manager = recycler.layoutManager as androidx.recyclerview.widget.LinearLayoutManager
                val position = manager.findFirstVisibleItemPosition()
                anchorId = recycler.adapter!!.getItemId(position)
                distance = manager.findViewByPosition(position)!!.top - recycler.paddingTop
                oldHeight = manager.findViewByPosition(position)!!.height
            }
            for ((text, count) in listOf("头部插入" to 121, "倒序" to 120, "增大行高" to 120)) {
                instrumentation.runOnMainSync {
                    (findView(root) { it is android.widget.Button && it.text == text } as android.widget.Button).performClick()
                }
                awaitView {
                    val recycler = list()!!
                    val manager = recycler.layoutManager as androidx.recyclerview.widget.LinearLayoutManager
                    val position = manager.findFirstVisibleItemPosition()
                    recycler.adapter!!.itemCount == count && position >= 0 && recycler.adapter!!.getItemId(position) == anchorId &&
                        kotlin.math.abs((manager.findViewByPosition(position)?.top ?: -1000) - recycler.paddingTop - distance) <= 1 &&
                        (text != "增大行高" || (manager.findViewByPosition(position)?.height ?: 0) > oldHeight)
                }
            }
        } finally { instrumentation.runOnMainSync { activity.finish() } }
    }

    @Test fun testHorizontalImageListRealGesturesAndReturn() {
        val intent = Intent(instrumentation.targetContext, MainActivity::class.java)
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK).putExtra("sample", "horizontal-list.json")
        val activity = instrumentation.startActivitySync(intent)
        try {
            fun list() = findView(activity.window.decorView) { it is androidx.recyclerview.widget.RecyclerView } as? androidx.recyclerview.widget.RecyclerView
            awaitView { list()?.adapter?.itemCount == 24 && (list()?.childCount ?: 0) > 0 }
            fun button(position: Int): android.widget.Button? {
                val row = (list()?.layoutManager as? androidx.recyclerview.widget.LinearLayoutManager)?.findViewByPosition(position)
                return row?.let { findView(it) { view -> view is android.widget.Button } as? android.widget.Button }
            }
            awaitView { button(0) != null && button(1) != null }
            instrumentation.runOnMainSync { button(0)!!.performClick() }
            awaitView { button(0)?.text == "已选中" }
            instrumentation.runOnMainSync { button(1)!!.performClick() }
            awaitView { button(0)?.text == "选中" && button(1)?.text == "已选中" }
            fun swipe(forward: Boolean) {
                val rect = android.graphics.Rect()
                instrumentation.runOnMainSync { list()!!.getGlobalVisibleRect(rect) }
                val from = if (forward) rect.right - 30f else rect.left + 30f
                val to = if (forward) rect.left + 30f else rect.right - 30f
                val y = rect.exactCenterY()
                val start = android.os.SystemClock.uptimeMillis()
                for (step in 0..8) {
                    val action = when (step) { 0 -> android.view.MotionEvent.ACTION_DOWN; 8 -> android.view.MotionEvent.ACTION_UP; else -> android.view.MotionEvent.ACTION_MOVE }
                    val event = android.view.MotionEvent.obtain(start, android.os.SystemClock.uptimeMillis(), action,
                        from + (to - from) * step / 8, y, 0)
                    instrumentation.sendPointerSync(event)
                    event.recycle()
                    android.os.SystemClock.sleep(15)
                }
                instrumentation.waitForIdleSync()
            }
            fun awaitVisibleContent() {
                awaitView {
                    val manager = list()!!.layoutManager as androidx.recyclerview.widget.LinearLayoutManager
                    val first = manager.findFirstVisibleItemPosition()
                    val last = manager.findLastVisibleItemPosition()
                    first >= 0 && (first..last).all { button(it) != null }
                }
            }
            repeat(16) { swipe(true); awaitVisibleContent() }
            awaitView { (list()!!.layoutManager as androidx.recyclerview.widget.LinearLayoutManager).findLastVisibleItemPosition() == 23 }
            fun capture(name: String) {
                val bitmap = instrumentation.uiAutomation.takeScreenshot()
                val output = InstrumentationRegistry.getArguments().getString("additionalTestOutputDir")
                val directory = output?.let { java.io.File(it).apply { mkdirs() } }
                    ?: instrumentation.targetContext.getExternalFilesDir(null)
                val file = java.io.File(directory, name)
                file.outputStream().use { bitmap.compress(android.graphics.Bitmap.CompressFormat.PNG, 100, it) }
                bitmap.recycle()
            }
            capture("android-horizontal-images-far.png")
            repeat(16) { swipe(false); awaitVisibleContent() }
            awaitView { (list()!!.layoutManager as androidx.recyclerview.widget.LinearLayoutManager).findFirstVisibleItemPosition() == 0 }
            awaitView { button(0)?.text == "选中" && button(1)?.text == "已选中" }
            capture("android-horizontal-images-return.png")
        } finally { instrumentation.runOnMainSync { activity.finish() } }
    }

    @Test fun testListPrefetchDoesNotStealVisibleCell() {
        val intent = Intent(instrumentation.targetContext, MainActivity::class.java)
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK).putExtra("sample", "horizontal-list.json")
        val activity = instrumentation.startActivitySync(intent)
        try {
            fun list() = findView(activity.window.decorView) { it is androidx.recyclerview.widget.RecyclerView }
                as androidx.recyclerview.widget.RecyclerView
            awaitView {
                val row = (list().layoutManager as androidx.recyclerview.widget.LinearLayoutManager).findViewByPosition(0)
                row != null && findView(row) { it is android.widget.Button } != null
            }
            instrumentation.runOnMainSync {
                val recycler = list()
                val visible = (recycler.layoutManager as androidx.recyclerview.widget.LinearLayoutManager).findViewByPosition(0)!!
                val button = findView(visible) { it is android.widget.Button }
                @Suppress("UNCHECKED_CAST")
                val adapter = recycler.adapter as androidx.recyclerview.widget.RecyclerView.Adapter<androidx.recyclerview.widget.RecyclerView.ViewHolder>
                // A detached holder must not take a component owned by an attached holder.
                val prefetched = adapter.createViewHolder(recycler, adapter.getItemViewType(0))
                adapter.bindViewHolder(prefetched, 0)
                assertSame("prefetch removed the visible cell", button, findView(visible) { it is android.widget.Button })
                adapter.onViewRecycled(prefetched)
            }
        } finally { instrumentation.runOnMainSync { activity.finish() } }
    }

    @Test fun testFastListWindowsNeverLeaveSettledVisibleCellsEmpty() {
        for (sample in listOf("horizontal-list.json", "list-stress.json")) {
            val intent = Intent(instrumentation.targetContext, MainActivity::class.java)
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK).putExtra("sample", sample)
            val activity = instrumentation.startActivitySync(intent)
            try {
                fun list() = findView(activity.window.decorView) { it is androidx.recyclerview.widget.RecyclerView }
                    as? androidx.recyclerview.widget.RecyclerView
                awaitView { (list()?.childCount ?: 0) > 0 }
                val count = if (sample == "horizontal-list.json") 24 else 120
                // Reverse touch direction while the previous fling is still running.
                repeat(20) { turn ->
                    val rect = android.graphics.Rect()
                    instrumentation.runOnMainSync { list()!!.getGlobalVisibleRect(rect) }
                    val horizontal = sample == "horizontal-list.json"
                    val forward = turn % 4 < 2
                    val from = if (horizontal) rect.right - 25f else rect.bottom - 25f
                    val to = if (horizontal) rect.left + 25f else rect.top + 25f
                    val start = android.os.SystemClock.uptimeMillis()
                    for (step in 0..4) {
                        val fraction = if (forward) step / 4f else 1 - step / 4f
                        val coordinate = from + (to - from) * fraction
                        val action = when (step) { 0 -> android.view.MotionEvent.ACTION_DOWN; 4 -> android.view.MotionEvent.ACTION_UP; else -> android.view.MotionEvent.ACTION_MOVE }
                        val event = android.view.MotionEvent.obtain(start, android.os.SystemClock.uptimeMillis(), action,
                            if (horizontal) coordinate else rect.exactCenterX(),
                            if (horizontal) rect.exactCenterY() else coordinate, 0)
                        instrumentation.sendPointerSync(event)
                        event.recycle()
                        android.os.SystemClock.sleep(10)
                    }
                }
                instrumentation.runOnMainSync { list()!!.stopScroll() }
                awaitView("$sample fling left visible cells empty") {
                    val manager = list()!!.layoutManager as androidx.recyclerview.widget.LinearLayoutManager
                    val first = manager.findFirstVisibleItemPosition()
                    val last = manager.findLastVisibleItemPosition()
                    val complete = first >= 0 && (first..last).all { index ->
                        manager.findViewByPosition(index)?.let { row -> findView(row) { it is com.templatex.android.TXNativeTextView || it is android.widget.TextView } } != null
                    }
                    complete
                }
                for (position in listOf(count - 3, 2, count / 2, count - 1, 0, count - 5, 1, count / 3, 0)) {
                    instrumentation.runOnMainSync {
                        val recycler = list()!!
                        recycler.stopScroll()
                        (recycler.layoutManager as androidx.recyclerview.widget.LinearLayoutManager).scrollToPositionWithOffset(position, 0)
                    }
                    instrumentation.waitForIdleSync()
                    awaitView("$sample target $position left visible cells empty") {
                        val recycler = list()!!
                        val manager = recycler.layoutManager as androidx.recyclerview.widget.LinearLayoutManager
                        val first = manager.findFirstVisibleItemPosition()
                        val last = manager.findLastVisibleItemPosition()
                        // Estimates near the end can clamp the anchor before measured
                        // heights arrive; inspect the actual viewport rather than the target.
                        val complete = first >= 0 && (first..last).all { index ->
                            val row = manager.findViewByPosition(index)
                            row != null && findView(row) { it is com.templatex.android.TXNativeTextView || it is android.widget.TextView } != null
                        }
                        complete
                    }
                }
            } finally { instrumentation.runOnMainSync { activity.finish() } }
        }
    }

    @Test fun testListImageCompletionAfterWindowRecycleIsIgnored() {
        val ready = CountDownLatch(1)
        val recycled = CountDownLatch(1)
        val failure = AtomicReference<String>()
        val completions = mutableListOf<(Drawable?) -> Unit>()
        var cancelled = false
        var runtime: TXTemplateEngine? = null
        var renderer: com.templatex.android.TXNativeRenderer? = null
        val source = instrumentation.targetContext.assets.open("rich-list.json").use { it.readBytes() }
        instrumentation.runOnMainSync {
            val host = android.widget.FrameLayout(instrumentation.targetContext)
            runtime = TXTemplateEngine(instrumentation.targetContext).apply {
                onError = { failure.set(it); ready.countDown(); recycled.countDown() }
            }
            val loader = object : TXImageLoader {
                override fun load(url: String, completion: (Drawable?) -> Unit): TXImageLoadTask {
                    completions.add(completion)
                    return TXImageLoadTask { cancelled = true }
                }
            }
            renderer = com.templatex.android.TXNativeRenderer(host, runtime!!, loader)
            runtime!!.onBatch = { batch ->
                renderer!!.apply(batch)
                if (renderer!!.resolvedNode("feed/0/photo/cell/image") != null) ready.countDown()
                if (ready.count == 0L && renderer!!.resolvedNode("feed/0/photo/cell/image") == null) recycled.countDown()
            }
            runtime!!.load(source, 390f)
        }
        try {
            assertTrue(ready.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
            lateinit var image: TXNativeImageView
            instrumentation.runOnMainSync {
                val recycler = renderer!!.viewForId("feed") as androidx.recyclerview.widget.RecyclerView
                @Suppress("UNCHECKED_CAST")
                val adapter = recycler.adapter as androidx.recyclerview.widget.RecyclerView.Adapter<androidx.recyclerview.widget.RecyclerView.ViewHolder>
                val holder = adapter.createViewHolder(recycler, adapter.getItemViewType(0))
                adapter.bindViewHolder(holder, 0)
                image = renderer!!.viewForId("feed/0/photo/cell/image") as TXNativeImageView
                assertEquals(1, completions.size)
                adapter.onViewRecycled(holder)
                assertSame(image, renderer!!.viewForId("feed/0/photo/cell/image"))
                adapter.bindViewHolder(holder, 0)
                assertSame(image, renderer!!.viewForId("feed/0/photo/cell/image"))
                assertEquals(1, completions.size)
                runtime!!.setListWindow("feed", 0, 0)
            }
            assertTrue(recycled.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
            instrumentation.runOnMainSync {
                assertTrue(cancelled)
                completions[0](ColorDrawable(0xff0000ff.toInt()))
                assertNull(image.drawable)
                assertNull(renderer!!.viewForId("feed/0/photo/cell/image"))
            }
        } finally { instrumentation.runOnMainSync { renderer?.close(); runtime?.close() } }
    }

    @Test fun testVirtualListCreatesOnlyVisibleNativeCells() {
        val mounted = CountDownLatch(1)
        val visible = CountDownLatch(1)
        val farVisible = CountDownLatch(1)
        val failure = AtomicReference<String>()
        var runtime: TXTemplateEngine? = null
        var renderer: com.templatex.android.TXNativeRenderer? = null
        val rows = (0 until 50).joinToString(",") { """{"key":"$it","type":"title","title":"Item $it"}""" }
        val json = """{"template":{"components":{"Cell":{"props":{"title":"string"},"root":{"id":"root","type":"Text","props":{"text":"${'$'}{props.title}"},"style":{"height":44}}}},"root":{"id":"feed","type":"List","props":{"items":"${'$'}{data.rows}"},"style":{"height":120},"cells":{"title":{"component":"Cell","props":{"title":"${'$'}{item.title}"}}}}},"data":{"rows":[$rows]}}"""
        instrumentation.runOnMainSync {
            val host = android.widget.FrameLayout(instrumentation.targetContext)
            runtime = TXTemplateEngine(instrumentation.targetContext).apply {
                onError = { failure.set(it); mounted.countDown() }
            }
            renderer = com.templatex.android.TXNativeRenderer(host, runtime!!, object : TXImageLoader {
                override fun load(url: String, completion: (Drawable?) -> Unit) = TXImageLoadTask {}
            })
            runtime!!.onBatch = { batch ->
                renderer!!.apply(batch)
                mounted.countDown()
                if (renderer!!.resolvedNode("feed/0/title/cell/root") != null) visible.countDown()
                if (renderer!!.resolvedNode("feed/40/title/cell/root") != null) farVisible.countDown()
            }
            runtime!!.load(json.toByteArray(), 200f)
        }
        try {
            assertTrue(mounted.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
            instrumentation.runOnMainSync {
                val recycler = renderer!!.viewForId("feed") as androidx.recyclerview.widget.RecyclerView
                assertEquals(50, recycler.adapter!!.itemCount)
                assertNull(renderer!!.viewForId("feed/49/title/cell/root"))
                @Suppress("UNCHECKED_CAST")
                val adapter = recycler.adapter as androidx.recyclerview.widget.RecyclerView.Adapter<androidx.recyclerview.widget.RecyclerView.ViewHolder>
                val holder = adapter.createViewHolder(recycler, adapter.getItemViewType(0))
                adapter.bindViewHolder(holder, 0)
                val offscreen = adapter.createViewHolder(recycler, adapter.getItemViewType(49))
                adapter.bindViewHolder(offscreen, 49)
                assertEquals((44 * recycler.resources.displayMetrics.density).roundToInt(), offscreen.itemView.layoutParams.height)
            }
            assertTrue(failure.get() ?: "window not delivered", visible.await(5, TimeUnit.SECONDS))
            instrumentation.runOnMainSync {
                val recycler = renderer!!.viewForId("feed") as androidx.recyclerview.widget.RecyclerView
                @Suppress("UNCHECKED_CAST")
                val adapter = recycler.adapter as androidx.recyclerview.widget.RecyclerView.Adapter<androidx.recyclerview.widget.RecyclerView.ViewHolder>
                val holder = adapter.createViewHolder(recycler, adapter.getItemViewType(0))
                adapter.bindViewHolder(holder, 0)
                assertNotNull(renderer!!.viewForId("feed/0/title/cell/root"))
                assertNull(renderer!!.viewForId("feed/49/title/cell/root"))
                runtime!!.setListWindow("feed", 40, 16)
            }
            assertTrue(failure.get() ?: "far window not delivered", farVisible.await(5, TimeUnit.SECONDS))
            instrumentation.runOnMainSync {
                val recycler = renderer!!.viewForId("feed") as androidx.recyclerview.widget.RecyclerView
                @Suppress("UNCHECKED_CAST")
                val adapter = recycler.adapter as androidx.recyclerview.widget.RecyclerView.Adapter<androidx.recyclerview.widget.RecyclerView.ViewHolder>
                val holder = adapter.createViewHolder(recycler, adapter.getItemViewType(40))
                adapter.bindViewHolder(holder, 40)
                assertNotNull(renderer!!.resolvedNode("feed/0/title/cell/root"))
                assertNotNull(renderer!!.viewForId("feed/40/title/cell/root"))
            }
        } finally { instrumentation.runOnMainSync { renderer?.close(); runtime?.close() } }
    }

    @Test fun testTypedListSelectsReusableCellComponents() {
        val loaded = CountDownLatch(1)
        val failure = AtomicReference<String>()
        var runtime: TXTemplateEngine? = null
        var requested = false
        val json = instrumentation.targetContext.assets.open("typed-list.json").use { it.readBytes() }
        instrumentation.runOnMainSync {
            runtime = TXTemplateEngine(instrumentation.targetContext, debugSnapshots = true).apply {
                onError = { failure.set(it); loaded.countDown() }
                onSnapshot = { snapshot ->
                    val nodes = snapshot.getJSONArray("nodes")
                    val byId = (0 until nodes.length()).associate {
                        val node = nodes.getJSONObject(it)
                        node.getString("id") to node.getString("text")
                    }
                    if (!requested) {
                        requested = true
                        setListWindow("feed", 0, 3)
                    } else if (byId["feed/a/title/cell/root"] != "First title" ||
                        byId["feed/b/note/cell/root"] != "A reusable note") failure.set("wrong typed list cells")
                    if (requested && byId.containsKey("feed/a/title/cell/root")) loaded.countDown()
                }
                load(json, 390f)
            }
        }
        try {
            assertTrue(loaded.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
        } finally { instrumentation.runOnMainSync { runtime?.close() } }
    }

    private val input = """{"template":{"root":{"id":"root","type":"Column","children":[
        {"id":"text","type":"Text","props":{"text":"${'$'}{data.title}"}},
        {"id":"button","type":"Button","props":{"text":"edit"},"events":{"press":{"action":"set","params":{"title":"${'$'}{concat(data.title,event.payload.suffix)}"}}}}
        ]}},"data":{"title":"initial"}}"""

    private fun typedStyle(json: String): TXGeneratedNodeProperties {
        val source = JSONObject(json)
        return TXGeneratedNodeProperties().also { properties ->
            source.keys().forEach { name -> properties.apply("View", "style", name, source.get(name)) }
        }
    }

    @Test fun testBorderSideColorsAndIndependentCornerRadius() {
        instrumentation.runOnMainSync {
            val border = TXBorderDrawable(1f)
            border.configure(typedStyle("""{"borderWidth":[4,4,4,8],"borderColor":["#0000ff","#00ff00","#0000ff","#ff0000"],
                "borderTopLeftRadius":["20%","20%"],"borderTopRightRadius":0,"borderBottomRightRadius":0,"borderBottomLeftRadius":0}"""))
            border.setBounds(0, 0, 100, 100)
            val bitmap = android.graphics.Bitmap.createBitmap(100, 100, android.graphics.Bitmap.Config.ARGB_8888)
            border.draw(android.graphics.Canvas(bitmap))
            assertEquals(0, android.graphics.Color.alpha(bitmap.getPixel(0, 0)))
            assertEquals(android.graphics.Color.RED, bitmap.getPixel(2, 30))
            assertEquals(android.graphics.Color.BLUE, bitmap.getPixel(30, 2))
            assertEquals(0, android.graphics.Color.alpha(bitmap.getPixel(50, 50)))
        }
    }

    @Test fun testMultipleOuterAndInsetShadowsOnView() {
        instrumentation.runOnMainSync {
            val context = instrumentation.targetContext
            val density = context.resources.displayMetrics.density
            val border = TXBorderDrawable(density)
            val style = typedStyle("""{"borderRadius":10,"boxShadow":[[0,0,0,5,0,"#ff0000ff"],[0,0,0,4,1,"#0000ffff"]]}""")
            border.configure(style)
            val host = android.widget.FrameLayout(context).apply { clipChildren = false; clipToPadding = false }
            val shadow = com.templatex.android.TXShadowFrameLayout(context)
            shadow.setContent(android.view.View(context))
            shadow.configure(style, border)
            val px = (100 * density).toInt()
            host.addView(shadow, android.widget.FrameLayout.LayoutParams(px, px).apply {
                leftMargin = (30 * density).toInt(); topMargin = (30 * density).toInt()
            })
            val size = (170 * density).toInt()
            val measure = android.view.View.MeasureSpec.makeMeasureSpec(size, android.view.View.MeasureSpec.EXACTLY)
            host.measure(measure, measure); host.layout(0, 0, size, size)
            val bitmap = android.graphics.Bitmap.createBitmap(size, size, android.graphics.Bitmap.Config.ARGB_8888)
            host.draw(android.graphics.Canvas(bitmap))
            assertTrue(android.graphics.Color.alpha(bitmap.getPixel((27 * density).toInt(), (80 * density).toInt())) > 0)
            val insetPixel = bitmap.getPixel((32 * density).toInt(), (80 * density).toInt())
            assertTrue("inset shadow should paint inside the View", android.graphics.Color.blue(insetPixel) > 0)
            bitmap.recycle()
        }
    }

    @Test fun testSharedDemoUsesReusableComposition() {
        val loaded = CountDownLatch(1)
        val edited = CountDownLatch(1)
        val failure = AtomicReference<String>()
        var action = ""
        var runtime: TXTemplateEngine? = null
        val json = instrumentation.targetContext.assets.open("card.json").use { it.readBytes() }
        instrumentation.runOnMainSync {
            runtime = TXTemplateEngine(instrumentation.targetContext, debugSnapshots = true).apply {
                onError = { failure.set(it); loaded.countDown(); edited.countDown() }
                onSnapshot = { snapshot ->
                    val nodes = snapshot.getJSONArray("nodes")
                    val byId = (0 until nodes.length()).associate {
                        val node = nodes.getJSONObject(it)
                        node.getString("id") to node
                    }
                    if (snapshot.getLong("revision") == 1L) {
                        if (nodes.length() != 22 || byId["compositionClicks/value"]?.getString("text") != "未触发" ||
                            byId["compositionItems/value"]?.getString("text") != "3 项") failure.set("wrong initial composition")
                        action = byId["edit"]?.getString("action") ?: ""
                        loaded.countDown()
                    } else if (snapshot.getLong("revision") == 2L) {
                        if (byId["compositionClicks/value"]?.getString("text") != "已触发") failure.set("composition did not refresh")
                        edited.countDown()
                    }
                }
                load(json, 390f)
            }
        }
        try {
            assertTrue(loaded.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
            assertTrue(action.isNotEmpty())
            instrumentation.runOnMainSync { runtime!!.dispatch(action) }
            assertTrue(edited.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
        } finally { instrumentation.runOnMainSync { runtime?.close() } }
    }

    @Test fun testReusableCompositionInstances() {
        val committed = CountDownLatch(1)
        val failure = AtomicReference<String>()
        var runtime: TXTemplateEngine? = null
        instrumentation.runOnMainSync {
            runtime = TXTemplateEngine(instrumentation.targetContext, debugSnapshots = true).apply {
                onError = { failure.set(it); committed.countDown() }
                onSnapshot = { snapshot ->
                    val nodes = snapshot.getJSONArray("nodes")
                    val labels = (0 until nodes.length()).associate {
                        val node = nodes.getJSONObject(it)
                        node.getString("id") to node.getString("text")
                    }
                    if (labels["left/root"] != "One" || labels["right/root"] != "Two") failure.set("wrong composition scope")
                    committed.countDown()
                }
                load("""{"template":{"components":{"Label":{"props":{"value":"string"},"root":{"id":"root","type":"Text","props":{"text":"${'$'}{props.value}"},"style":{"height":20}}}},"root":{"id":"page","type":"Column","children":[{"id":"left","type":"Component","component":"Label","props":{"value":"${'$'}{data.left}"}},{"id":"right","type":"Component","component":"Label","props":{"value":"${'$'}{data.right}"}}]}},"data":{"left":"One","right":"Two"}}""".toByteArray(), 200f)
            }
        }
        try {
            assertTrue(committed.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
        } finally { instrumentation.runOnMainSync { runtime?.close() } }
    }

    @Test fun testBusinessComponentRegistry() {
        val initial = CountDownLatch(1)
        val updated = CountDownLatch(1)
        val failure = AtomicReference<String>()
        var runtime: TXTemplateEngine? = null
        instrumentation.runOnMainSync {
            runtime = TXTemplateEngine(instrumentation.targetContext, debugSnapshots = true).apply {
                components.register("""{"name":"BusinessBadge","props":{"label":"string"}}""", object : com.templatex.android.TXNativeComponentRegistry.Factory {
                    override fun create(context: android.content.Context, node: JSONObject) = android.widget.TextView(context)
                    override fun update(view: android.view.View, node: JSONObject) {
                        (view as android.widget.TextView).text = node.getJSONObject("props").getString("label")
                    }
                })
                onError = { failure.set(it); initial.countDown(); updated.countDown() }
                onSnapshot = { snapshot ->
                    val node = snapshot.getJSONArray("nodes").getJSONObject(0)
                    val view = components.create(instrumentation.targetContext, node)!!
                    components.update(view, node)
                    if (snapshot.getLong("revision") == 1L) {
                        if ((view as android.widget.TextView).text != "Draft") failure.set("wrong initial prop")
                        initial.countDown()
                    } else {
                        if ((view as android.widget.TextView).text != "Published") failure.set("wrong updated prop")
                        updated.countDown()
                    }
                }
                load("""{"template":{"root":{"id":"badge","type":"BusinessBadge","props":{"label":"${'$'}{data.label}"},"style":{"height":24}}},"data":{"label":"Draft"}}""".toByteArray(), 200f)
            }
        }
        try {
            assertTrue(initial.await(5, TimeUnit.SECONDS))
            instrumentation.runOnMainSync { runtime!!.updateData("""{"label":"Published"}""") }
            assertTrue(updated.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
        } finally { instrumentation.runOnMainSync { runtime?.close() } }
    }

    @Test fun testCardSingleChildLayout() {
        val committed = CountDownLatch(1)
        val failure = AtomicReference<String>()
        var runtime: TXTemplateEngine? = null
        instrumentation.runOnMainSync {
            assertNotNull(TXNativeCardView(instrumentation.targetContext).contentView.background)
            runtime = TXTemplateEngine(instrumentation.targetContext, debugSnapshots = true).apply {
                onError = { failure.set(it); committed.countDown() }
                onSnapshot = { snapshot ->
                    val nodes = snapshot.getJSONArray("nodes")
                    if (snapshot.getDouble("height") != 52.0 ||
                        nodes.getJSONObject(0).getString("type") != "Card" ||
                        nodes.getJSONObject(1).getDouble("x") != 16.0) failure.set("wrong Card layout")
                    committed.countDown()
                }
                load("""{"template":{"root":{"id":"surface","type":"Card","children":[{"id":"body","type":"View","style":{"height":20}}]}},"data":{}}""".toByteArray(), 200f)
            }
        }
        try {
            assertTrue(committed.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
        } finally { instrumentation.runOnMainSync { runtime?.close() } }
    }

    @Test fun testRoundedCardClipsContentWithoutClippingShadow() {
        val mounted = CountDownLatch(1)
        val updated = CountDownLatch(1)
        val failure = AtomicReference<String>()
        var runtime: TXTemplateEngine? = null
        var renderer: com.templatex.android.TXNativeRenderer? = null
        instrumentation.runOnMainSync {
            val host = android.widget.FrameLayout(instrumentation.targetContext)
            runtime = TXTemplateEngine(instrumentation.targetContext).apply {
                onError = { failure.set(it); mounted.countDown(); updated.countDown() }
            }
            renderer = com.templatex.android.TXNativeRenderer(host, runtime!!, object : TXImageLoader {
                override fun load(url: String, completion: (Drawable?) -> Unit) = TXImageLoadTask {}
            })
            runtime!!.onBatch = { batch ->
                renderer!!.apply(batch)
                if (mounted.count > 0) mounted.countDown() else updated.countDown()
            }
            runtime!!.load("""{"template":{"root":{"id":"card","type":"Card","style":{"width":120,"height":80,"borderRadius":"${'$'}{data.radius}","overflow":"${'$'}{data.overflow}"},"children":[
                {"id":"body","type":"View","style":{"width":120,"height":80,"backgroundColor":"#ff0000","borderRadius":8},"children":[
                    {"id":"image","type":"Image","props":{"url":"asset://cover"},"style":{"width":120,"height":80}}
                ]}
            ]}},"data":{"radius":20,"overflow":"hidden"}}""".toByteArray(), 200f)
        }
        try {
            assertTrue(mounted.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
            instrumentation.runOnMainSync {
                val card = renderer!!.viewForId("card") as TXNativeCardView
                val body = renderer!!.viewForId("body") as android.widget.FrameLayout
                assertSame(card.contentView, body.parent.parent)
                assertTrue(card.contentView.clipsContent)
                assertFalse(card.clipChildren)
                assertEquals(0f, card.elevation)
                assertEquals(android.view.View.LAYER_TYPE_NONE, card.getChildAt(0).layerType)
                assertTrue((body as com.templatex.android.TXClipFrameLayout).clipsContent)
            }
            instrumentation.runOnMainSync { runtime!!.updateData("""{"radius":8,"overflow":"visible"}""") }
            assertTrue(updated.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
            instrumentation.runOnMainSync {
                val card = renderer!!.viewForId("card") as TXNativeCardView
                assertFalse(card.contentView.clipsContent)
                assertEquals(0f, card.elevation)
            }
        } finally { instrumentation.runOnMainSync { renderer?.close(); runtime?.close() } }
    }

    @Test fun testCardShadowPaintsOutsideItsFrame() {
        instrumentation.runOnMainSync {
            val context = instrumentation.targetContext
            val density = context.resources.displayMetrics.density
            fun px(value: Int) = (value * density).toInt()
            val host = android.widget.FrameLayout(context).apply {
                clipChildren = false
                clipToPadding = false
            }
            host.addView(TXNativeCardView(context), android.widget.FrameLayout.LayoutParams(px(120), px(80)).apply {
                leftMargin = px(30)
                topMargin = px(30)
            })
            val size = px(200)
            val measure = android.view.View.MeasureSpec.makeMeasureSpec(size, android.view.View.MeasureSpec.EXACTLY)
            host.measure(measure, measure)
            host.layout(0, 0, size, size)
            val bitmap = android.graphics.Bitmap.createBitmap(size, size, android.graphics.Bitmap.Config.ARGB_8888)
            host.draw(android.graphics.Canvas(bitmap))
            assertTrue("shadow should paint beyond the Card frame",
                android.graphics.Color.alpha(bitmap.getPixel(px(27), px(70))) > 0)
            assertEquals(android.graphics.Color.TRANSPARENT, bitmap.getPixel(px(5), px(70)))
            bitmap.recycle()
        }
    }

    @Test fun testImageRatioAndPlatformLoaderCancellation() {
        val loaded = CountDownLatch(1)
        val updated = CountDownLatch(1)
        val failure = AtomicReference<String>()
        val completions = mutableListOf<(Drawable?) -> Unit>()
        var cancelled = false
        val loader = object : TXImageLoader {
            override fun load(url: String, completion: (Drawable?) -> Unit): TXImageLoadTask {
                completions.add(completion)
                return TXImageLoadTask { if (url.endsWith("old.png")) cancelled = true }
            }
        }
        var runtime: TXTemplateEngine? = null
        lateinit var view: TXNativeImageView
        instrumentation.runOnMainSync {
            view = TXNativeImageView(instrumentation.targetContext, loader)
            runtime = TXTemplateEngine(instrumentation.targetContext, debugSnapshots = true).apply {
                onError = { failure.set(it); loaded.countDown(); updated.countDown() }
                onSnapshot = { snapshot ->
                    val node = snapshot.getJSONArray("nodes").getJSONObject(0)
                    if (node.getDouble("height") != 100.0) failure.set("wrong image aspect ratio")
                    view.configure(node)
                    if (snapshot.getLong("revision") == 1L) loaded.countDown() else updated.countDown()
                }
                load("""{"template":{"root":{"id":"image","type":"Image","props":{"url":"${'$'}{data.url}"},"style":{"aspectRatio":2}}},"data":{"url":"https://example.com/old.png"}}""".toByteArray(), 200f)
            }
        }
        try {
            assertTrue(loaded.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
            instrumentation.runOnMainSync { runtime!!.updateData("""{"url":"https://example.com/new.png"}""") }
            assertTrue(updated.await(5, TimeUnit.SECONDS))
            instrumentation.runOnMainSync {
                assertTrue(cancelled)
                completions[0](ColorDrawable(0xff0000ff.toInt()))
                assertNull(view.drawable)
                val latest = ColorDrawable(0xff00ff00.toInt())
                completions[1](latest)
                assertSame(latest, view.drawable)
            }
            assertNull(failure.get())
        } finally { instrumentation.runOnMainSync { runtime?.close() } }
    }

    @Test fun testSharedAspectRatioAndAutoDimensions() {
        val initial = CountDownLatch(1)
        val updated = CountDownLatch(1)
        val failure = AtomicReference<String>()
        var first: JSONObject? = null
        var second: JSONObject? = null
        var runtime: TXTemplateEngine? = null
        instrumentation.runOnMainSync {
            runtime = TXTemplateEngine(instrumentation.targetContext, debugSnapshots = true).apply {
                onError = { failure.set(it); initial.countDown(); updated.countDown() }
                onSnapshot = { snapshot ->
                    when (snapshot.getLong("revision")) {
                        1L -> { first = snapshot; initial.countDown() }
                        2L -> { second = snapshot; updated.countDown() }
                    }
                }
                load("""{"template":{"root":{"id":"root","type":"View","style":{"width":200,"height":300},"children":[
                    {"id":"view","type":"View","style":{"width":"${'$'}{data.width}","height":"auto","aspectRatio":"${'$'}{data.ratio}"}},
                    {"id":"text","type":"Text","props":{"text":"Ratio"},"style":{"width":60,"height":"auto","aspectRatio":2}},
                    {"id":"image","type":"Image","props":{"url":"asset://cover"},"style":{"width":100,"height":"auto","aspectRatio":2}}
                ]}},"data":{"width":80,"ratio":2}}""".toByteArray(), 200f)
            }
        }
        fun node(snapshot: JSONObject, id: String): JSONObject {
            val nodes = snapshot.getJSONArray("nodes")
            return (0 until nodes.length()).map { nodes.getJSONObject(it) }.first { it.getString("id") == id }
        }
        try {
            assertTrue(initial.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
            assertEquals(40.0, node(first!!, "view").getDouble("height"), 0.01)
            assertEquals(30.0, node(first!!, "text").getDouble("height"), 0.01)
            assertEquals(50.0, node(first!!, "image").getDouble("height"), 0.01)
            instrumentation.runOnMainSync { runtime!!.updateData("""{"width":"auto","ratio":4}""") }
            assertTrue(updated.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
            assertEquals(200.0, node(second!!, "view").getDouble("width"), 0.01)
            assertEquals(50.0, node(second!!, "view").getDouble("height"), 0.01)
        } finally { instrumentation.runOnMainSync { runtime?.close() } }
    }

    @Test fun testAsyncOrderAndCloseFromCallback() {
        val first = CountDownLatch(1)
        val final = CountDownLatch(1)
        val failure = AtomicReference<String>()
        var runtime: TXTemplateEngine? = null
        var event = ""
        instrumentation.runOnMainSync {
            runtime = TXTemplateEngine(instrumentation.targetContext, debugSnapshots = true).apply {
                onError = { failure.set(it); first.countDown(); final.countDown() }
                onSnapshot = { snapshot ->
                    if (Looper.myLooper() != Looper.getMainLooper()) failure.set("callback is not on UI")
                    val nodes = snapshot.getJSONArray("nodes")
                    event = nodes.getJSONObject(2).getString("action")
                    first.countDown()
                }
                load(input.toByteArray(), 320f)
            }
        }
        try {
            assertTrue(first.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
            instrumentation.runOnMainSync {
                runtime!!.onSnapshot = { snapshot ->
                    if (snapshot.getLong("revision") == 3L) {
                        val nodes = snapshot.getJSONArray("nodes")
                        val changed = (0 until nodes.length()).map { nodes.getJSONObject(it) }.firstOrNull { it.getString("id") == "text" }
                        if (changed?.getString("text") != "latest!") failure.set("event used stale state")
                        runtime!!.close() // Reentrant teardown inside the native commit callback.
                        final.countDown()
                    }
                }
                runtime!!.updateData("""{"title":"latest"}""")
                runtime!!.dispatch(event, """{"suffix":"!"}""")
            }
            assertTrue(final.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
        } finally { instrumentation.runOnMainSync { runtime?.close() } }
    }

    @Test fun testCloseBeforeInitializationAndPendingWork() {
        val failure = AtomicReference<String>()
        instrumentation.runOnMainSync {
            repeat(40) {
                TXTemplateEngine(instrumentation.targetContext, debugSnapshots = true).apply {
                    onSnapshot = { failure.set("callback after close") }
                    load(input.toByteArray(), 320f)
                    updateData("""{"title":"cancelled"}""")
                    resize(390f)
                    close()
                    close()
                }
            }
        }
        instrumentation.waitForIdleSync()
        assertNull(failure.get())
    }

    @Test fun testActivityCreateAndDestroy() {
        repeat(3) {
            val intent = Intent(instrumentation.targetContext, MainActivity::class.java)
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
            val activity = instrumentation.startActivitySync(intent)
            instrumentation.runOnMainSync { activity.finish() }
            instrumentation.waitForIdleSync()
        }
    }

    @Test fun testExampleLongListRouteLoads120Rows() {
        val intent = Intent(instrumentation.targetContext, MainActivity::class.java)
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
            .putExtra("sample", "virtual-list.json")
        val activity = instrumentation.startActivitySync(intent)
        try {
            fun findList(view: android.view.View): androidx.recyclerview.widget.RecyclerView? {
                if (view is androidx.recyclerview.widget.RecyclerView) return view
                if (view is android.view.ViewGroup) {
                    for (index in 0 until view.childCount) {
                        findList(view.getChildAt(index))?.let { return it }
                    }
                }
                return null
            }
            val loaded = CountDownLatch(1)
            val handler = android.os.Handler(Looper.getMainLooper())
            val deadline = android.os.SystemClock.uptimeMillis() + 5000
            val check = object : Runnable {
                override fun run() {
                    if (findList(activity.window.decorView)?.adapter?.itemCount == 120) loaded.countDown()
                    else if (android.os.SystemClock.uptimeMillis() < deadline) handler.postDelayed(this, 50)
                }
            }
            instrumentation.runOnMainSync { check.run() }
            assertTrue(loaded.await(5, TimeUnit.SECONDS))
            val reachedEnd = CountDownLatch(1)
            instrumentation.runOnMainSync {
                val list = findList(activity.window.decorView)!!
                var ancestor = list.parent
                while (ancestor is android.view.View) {
                    assertFalse(ancestor is android.widget.ScrollView)
                    ancestor = ancestor.parent
                }
                list.scrollToPosition(119)
                val endCheck = object : Runnable {
                    override fun run() {
                        val manager = list.layoutManager as androidx.recyclerview.widget.LinearLayoutManager
                        if (manager.findLastVisibleItemPosition() == 119) reachedEnd.countDown()
                        else if (android.os.SystemClock.uptimeMillis() < deadline + 5000) handler.postDelayed(this, 50)
                    }
                }
                handler.post(endCheck)
            }
            assertTrue("120th row did not become visible", reachedEnd.await(5, TimeUnit.SECONDS))
        } finally {
            instrumentation.runOnMainSync { activity.finish() }
        }
    }

    @Test fun testRichListRouteRendersNestedImageAndHandlesCellClick() {
        val intent = Intent(instrumentation.targetContext, MainActivity::class.java)
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK).putExtra("sample", "rich-list.json")
        val activity = instrumentation.startActivitySync(intent)
        try {
            fun find(view: android.view.View, predicate: (android.view.View) -> Boolean): android.view.View? {
                if (predicate(view)) return view
                if (view is android.view.ViewGroup) for (index in 0 until view.childCount)
                    find(view.getChildAt(index), predicate)?.let { return it }
                return null
            }
            val buttonReady = CountDownLatch(1)
            val selected = CountDownLatch(1)
            val handler = android.os.Handler(Looper.getMainLooper())
            val deadline = android.os.SystemClock.uptimeMillis() + 5000
            val locate = object : Runnable {
                override fun run() {
                    val root = activity.window.decorView
                    val list = find(root) { it is androidx.recyclerview.widget.RecyclerView } as? androidx.recyclerview.widget.RecyclerView
                    val image = find(root) { it is TXNativeImageView }
                    val button = find(root) { it is android.widget.Button && it.text == "点击 cell" }
                    if (list?.adapter?.itemCount == 24 && image != null && button != null) buttonReady.countDown()
                    else if (android.os.SystemClock.uptimeMillis() < deadline) handler.postDelayed(this, 50)
                }
            }
            instrumentation.runOnMainSync { locate.run() }
            assertTrue("rich cell was not mounted", buttonReady.await(5, TimeUnit.SECONDS))
            instrumentation.runOnMainSync {
                val button = find(activity.window.decorView) { it is android.widget.Button && it.text == "点击 cell" }!!
                button.performClick()
                val check = object : Runnable {
                    override fun run() {
                        val text = find(activity.window.decorView) { it.contentDescription == "已选行：0" }
                        if (text != null) selected.countDown()
                        else if (android.os.SystemClock.uptimeMillis() < deadline + 5000) handler.postDelayed(this, 50)
                    }
                }
                handler.post(check)
            }
            assertTrue("cell click did not update input state", selected.await(5, TimeUnit.SECONDS))
        } finally { instrumentation.runOnMainSync { activity.finish() } }
    }

    @Test fun testHorizontalListRouteScrollsToLastCell() {
        val intent = Intent(instrumentation.targetContext, MainActivity::class.java)
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK).putExtra("sample", "horizontal-list.json")
        val activity = instrumentation.startActivitySync(intent)
        try {
            fun findList(view: android.view.View): androidx.recyclerview.widget.RecyclerView? {
                if (view is androidx.recyclerview.widget.RecyclerView) return view
                if (view is android.view.ViewGroup) for (index in 0 until view.childCount)
                    findList(view.getChildAt(index))?.let { return it }
                return null
            }
            val loaded = CountDownLatch(1)
            val end = CountDownLatch(1)
            val handler = android.os.Handler(Looper.getMainLooper())
            val deadline = android.os.SystemClock.uptimeMillis() + 5000
            val check = object : Runnable {
                override fun run() {
                    val list = findList(activity.window.decorView)
                    if (list?.adapter?.itemCount == 24) loaded.countDown()
                    else if (android.os.SystemClock.uptimeMillis() < deadline) handler.postDelayed(this, 50)
                }
            }
            instrumentation.runOnMainSync { check.run() }
            assertTrue(loaded.await(5, TimeUnit.SECONDS))
            instrumentation.runOnMainSync {
                val list = findList(activity.window.decorView)!!
                val manager = list.layoutManager as androidx.recyclerview.widget.LinearLayoutManager
                assertEquals(androidx.recyclerview.widget.RecyclerView.HORIZONTAL, manager.orientation)
                list.scrollToPosition(23)
                val endCheck = object : Runnable {
                    override fun run() {
                        if (manager.findLastVisibleItemPosition() == 23) end.countDown()
                        else if (android.os.SystemClock.uptimeMillis() < deadline + 5000) handler.postDelayed(this, 50)
                    }
                }
                handler.post(endCheck)
            }
            assertTrue("last horizontal cell was not visible", end.await(5, TimeUnit.SECONDS))
        } finally { instrumentation.runOnMainSync { activity.finish() } }
    }

    @Test fun testOperationErrorIsNotCoalescedWithVisualSnapshot() {
        val loaded = CountDownLatch(1)
        val failed = CountDownLatch(1)
        val message = AtomicReference<String>()
        var runtime: TXTemplateEngine? = null
        instrumentation.runOnMainSync {
            runtime = TXTemplateEngine(instrumentation.targetContext, debugSnapshots = true).apply {
                onSnapshot = { loaded.countDown() }
                onError = { message.set(it); failed.countDown() }
                load(input.toByteArray(), 390f)
            }
        }
        try {
            assertTrue(loaded.await(5, TimeUnit.SECONDS))
            instrumentation.runOnMainSync {
                runtime!!.dispatch("invalid")
                runtime!!.resize(320f)
            }
            assertTrue(failed.await(5, TimeUnit.SECONDS))
            assertTrue(message.get().contains("event handle"))
        } finally { instrumentation.runOnMainSync { runtime?.close() } }
    }
}
