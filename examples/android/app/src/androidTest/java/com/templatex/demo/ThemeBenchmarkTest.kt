package com.templatex.demo

import android.view.View
import android.widget.FrameLayout
import androidx.test.platform.app.InstrumentationRegistry
import com.templatex.android.TemplateImageLoader
import com.templatex.android.TemplateImageLoadTask
import com.templatex.android.NativeRenderer
import com.templatex.android.TemplateEngine
import com.templatex.android.TemplateConfiguration
import org.json.JSONArray
import org.json.JSONObject
import org.junit.Assert.*
import org.junit.Test
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicReference

class ThemeBenchmarkTest {
    @Test fun themeViewBenchmark() {
        val instrumentation = InstrumentationRegistry.getInstrumentation()
        val context = instrumentation.targetContext
        val samples = linkedMapOf<String, MutableList<Double>>()
        fun now() = System.nanoTime() / 1_000_000.0
        fun record(name: String, duration: Double, iteration: Int) { if (iteration >= 10) samples.getOrPut(name) { mutableListOf() }.add(duration) }
        val input = JSONObject(context.assets.open("theme.json").bufferedReader().use { it.readText() }).toString()
        val tokens = JSONObject(context.assets.open("example-theme.json").bufferedReader().use { it.readText() }).getJSONObject("dark")
        val fonts = tokens.getJSONObject("font")
        fonts.keys().forEach { key -> fonts.getJSONObject(key).let { font -> font.put("fontSize", font.getDouble("fontSize") * 1.25); font.put("lineHeight", font.getDouble("lineHeight") * 1.25) } }
        fun resolve(value: Any): Any = when (value) {
            is JSONObject -> JSONObject().apply { value.keys().forEach { put(it, resolve(value.get(it))) } }
            is JSONArray -> JSONArray().apply { (0 until value.length()).forEach { put(resolve(value.get(it))) } }
            is String -> if (value.startsWith("\${theme.") && value.endsWith("}")) value.substring(8, value.length - 1).split('.').fold(tokens as Any) { current, key -> (current as JSONObject).get(key) } else value
            else -> value
        }
        val literal = resolve(JSONObject(input)).toString().toByteArray()
        val expression = input.toByteArray()
        val failure = AtomicReference<String>()
        val loader = object : TemplateImageLoader { override fun load(url: String, completion: (android.graphics.drawable.Drawable?) -> Unit): TemplateImageLoadTask? = null }
        instrumentation.runOnMainSync {
            ExampleThemeTokenProvider.initialize(context.assets)
            ExampleThemeTokenProvider.isDark = true; ExampleThemeTokenProvider.scale = 1.25f
            TemplateConfiguration.configure(ExampleThemeTokenProvider)
        }
        fun layout(host: FrameLayout) {
            val width = (390 * context.resources.displayMetrics.density).toInt()
            host.measure(View.MeasureSpec.makeMeasureSpec(width, View.MeasureSpec.EXACTLY), View.MeasureSpec.makeMeasureSpec(0, View.MeasureSpec.UNSPECIFIED))
            host.layout(0, 0, width, host.measuredHeight)
        }
        for (i in 0 until 70) {
            val modes = if (i % 2 == 0) listOf("expression" to expression, "literal" to literal) else listOf("literal" to literal, "expression" to expression)
            for ((name, source) in modes) {
                val done = CountDownLatch(1)
                lateinit var runtime: TemplateEngine
                lateinit var renderer: NativeRenderer
                instrumentation.runOnMainSync {
                    val start = now()
                    val host = FrameLayout(context)
                    runtime = TemplateEngine(context)
                    renderer = NativeRenderer(host, runtime, loader)
                    runtime.onError = { failure.set(it); done.countDown() }
                    runtime.onBatch = {
                        val apply = now(); renderer.apply(it); layout(host)
                        record("apply_layout_$name", now() - apply, i)
                        record("ready_$name", now() - start, i)
                        done.countDown()
                    }
                    runtime.load(source, 390f)
                }
                assertTrue(done.await(10, TimeUnit.SECONDS)); assertNull(failure.get())
                instrumentation.runOnMainSync { assertNotNull(renderer.viewForId("theme-title")); runtime.close(); renderer.close() }
            }
        }
        lateinit var runtime: TemplateEngine
        lateinit var renderer: NativeRenderer
        lateinit var host: FrameLayout
        var done = CountDownLatch(1)
        instrumentation.runOnMainSync {
            host = FrameLayout(context); runtime = TemplateEngine(context); renderer = NativeRenderer(host, runtime, loader)
            runtime.onError = { failure.set(it); done.countDown() }
            runtime.onBatch = { renderer.apply(it); layout(host); done.countDown() }
            runtime.load(expression, 390f)
        }
        assertTrue(done.await(10, TimeUnit.SECONDS)); assertNull(failure.get())
        try {
            for (name in listOf("color", "font")) for (i in 0 until 70) {
                done = CountDownLatch(1)
                instrumentation.runOnMainSync {
                    val start = now()
                    runtime.onBatch = {
                        val apply = now(); renderer.apply(it); layout(host)
                        record("apply_layout_$name", now() - apply, i)
                        record("ready_$name", now() - start, i)
                        done.countDown()
                    }
                    if (name == "color") ExampleThemeTokenProvider.isDark = !ExampleThemeTokenProvider.isDark else ExampleThemeTokenProvider.scale = if (ExampleThemeTokenProvider.scale == 1f) 1.25f else 1f
                    TemplateConfiguration.refreshTheme()
                }
                assertTrue(done.await(10, TimeUnit.SECONDS)); assertNull(failure.get())
            }
        } finally { instrumentation.runOnMainSync { runtime.close(); renderer.close() } }
        val result = JSONObject()
        samples.forEach { (name, values) ->
            val sorted = values.sorted()
            result.put(name, JSONObject().put("n", values.size).put("p50_ms", sorted[sorted.size / 2]).put("p95_ms", sorted[((sorted.size - 1) * 0.95).toInt()]).put("mean_ms", values.average()))
        }
        android.util.Log.i("THEME_BENCH_ANDROID", result.toString())
        println("THEME_BENCH_ANDROID $result")
    }
}
