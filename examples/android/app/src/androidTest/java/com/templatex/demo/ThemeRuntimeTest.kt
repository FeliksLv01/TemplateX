package com.templatex.demo

import androidx.test.platform.app.InstrumentationRegistry
import com.templatex.android.Runtime
import com.templatex.android.TemplateXConfiguration
import org.json.JSONObject
import org.junit.Assert.*
import org.junit.Test
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicReference

class ThemeRuntimeTest {
    @Test fun resolvedFontMetricsUseDeviceDensityOnce() {
        val context = InstrumentationRegistry.getInstrumentation().targetContext
        val density = context.resources.displayMetrics.density
        val paint = android.text.TextPaint(android.text.TextPaint.ANTI_ALIAS_FLAG).apply {
            textSize = 24f * density
            typeface = android.graphics.Typeface.create(android.graphics.Typeface.DEFAULT, 400, false)
        }
        val input = """{"text":"MMMM","fontSize":24,"fontWeight":400,"maxLines":0}""".toByteArray()
        val measured = com.templatex.android.NativeTextMeasurer(context).measure(input, 320f, 1, 0f, 0)
        val expected = kotlin.math.ceil(paint.measureText("MMMM")) / density
        assertEquals(expected, measured[0], 1f / density)
    }

    @Test fun globalThemeUpdatesLiveInstancesAndRetainsData() {
        val instrumentation = InstrumentationRegistry.getInstrumentation()
        lateinit var first: Runtime
        lateinit var second: Runtime
        var done = CountDownLatch(2)
        val error = AtomicReference<String>()
        val snapshots = mutableMapOf<Int, JSONObject>()
        val input = instrumentation.targetContext.assets.open("theme.json").use { it.readBytes() }
        fun submit(task: () -> Unit) {
            done = CountDownLatch(2)
            instrumentation.runOnMainSync(task)
            assertTrue(done.await(10, TimeUnit.SECONDS))
            assertNull(error.get())
        }
        fun node(snapshot: JSONObject, id: String): JSONObject {
            val nodes = snapshot.getJSONArray("nodes")
            return (0 until nodes.length()).map { nodes.getJSONObject(it) }.first { it.getString("id") == id }
        }
        instrumentation.runOnMainSync {
            ExampleThemeTokenProvider.initialize(instrumentation.targetContext.assets)
            ExampleThemeTokenProvider.isDark = false
            ExampleThemeTokenProvider.scale = 1f
            TemplateXConfiguration.configure(ExampleThemeTokenProvider)
            first = Runtime(instrumentation.targetContext, true)
            second = Runtime(instrumentation.targetContext, true)
            listOf(first, second).forEachIndexed { index, engine ->
                engine.onError = { error.set(it); done.countDown() }
                engine.onSnapshot = { snapshots[index] = it; done.countDown() }
            }
        }
        try {
            submit { first.load(input, 320f); second.load(input, 320f) }
            val height = snapshots.getValue(0).getDouble("height")
            submit { first.updateData("""{"clicks":3}"""); second.updateData("""{"clicks":0}""") }
            submit { ExampleThemeTokenProvider.isDark = true; TemplateXConfiguration.refreshTheme() }
            assertEquals("#F9F9FDE3", node(snapshots.getValue(0), "theme-title").getString("color"))
            assertEquals(node(snapshots.getValue(0), "theme-title").getString("color"), node(snapshots.getValue(1), "theme-title").getString("color"))
            assertEquals("已点击，状态保留", node(snapshots.getValue(0), "theme-counter").getString("text"))
            assertEquals(height, snapshots.getValue(0).getDouble("height"), 0.01)
            submit { ExampleThemeTokenProvider.scale = 1.25f; TemplateXConfiguration.refreshTheme() }
            assertTrue(snapshots.getValue(0).getDouble("height") > height)
            assertEquals(30.0, node(snapshots.getValue(0), "theme-title").getDouble("fontSize"), 0.01)
            instrumentation.runOnMainSync { first.close(); second.close() }
            instrumentation.runOnMainSync {
                ExampleThemeTokenProvider.isDark = false; ExampleThemeTokenProvider.scale = 1f
                TemplateXConfiguration.refreshTheme()
            }
        } finally {
            instrumentation.runOnMainSync { first.close(); second.close() }
        }
    }
}
