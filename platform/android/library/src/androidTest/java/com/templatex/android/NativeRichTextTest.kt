package com.templatex.android

import android.graphics.Bitmap
import android.graphics.Canvas
import android.text.style.ReplacementSpan
import android.view.MotionEvent
import androidx.test.platform.app.InstrumentationRegistry
import org.json.JSONArray
import org.junit.Assert.*
import org.junit.Test

class NativeRichTextTest {
    @Test fun wrapsMixedRunsDrawsAndHitsAction() {
        val instrument = InstrumentationRegistry.getInstrumentation()
        instrument.runOnMainSync {
            val context = instrument.targetContext
            val density = context.resources.displayMetrics.density
            val runs = JSONArray("""[{"type":"text","text":"Open","action":"open","backgroundColor":"#224466","borderRadius":4},{"type":"image","width":16,"height":20,"url":"fixture"},{"type":"text","text":" more text that wraps across lines"}]""")
            val content = richContent(parseRichSpans(runs)!!, density)
            assertEquals(2, content.getSpans(0,content.length,ReplacementSpan::class.java).size)
            val measurer = NativeTextMeasurer(context)
            val spec = TextSpec(runs.toString(),16.0,400,0,"left",0.0,0.0,"")
            val narrow = measurer.measureRich(spec,80f,1)
            assertTrue(narrow[1] > measurer.measureRich(spec,400f,1)[1])
            var requests = 0
            val view = NativeRichTextView(context, object: TemplateImageLoader {
                override fun load(url:String,completion:(android.graphics.drawable.Drawable?)->Unit):TemplateImageLoadTask? {
                    requests++
                    completion(android.graphics.drawable.ColorDrawable(android.graphics.Color.RED))
                    return null
                }
            },measurer)
            val p = GeneratedNodeProperties().apply {
                apply("RichText","props","spans",runs)
                apply("RichText","style","fontSize",16)
            }.richTextProperties
            view.configure(p,80.0,FloatArray(4))
            view.configure(p,80.0,FloatArray(4))
            assertEquals(1,requests)
            val bitmap = Bitmap.createBitmap((80*density).toInt(),(narrow[1]*density).toInt(),Bitmap.Config.ARGB_8888)
            view.layout(0,0,bitmap.width,bitmap.height)
            view.draw(Canvas(bitmap))
            val pixels = IntArray(bitmap.width*bitmap.height)
            bitmap.getPixels(pixels,0,bitmap.width,0,0,bitmap.width,bitmap.height)
            assertTrue(pixels.any { it == android.graphics.Color.RED })
            var action:String? = null
            view.onSpan = { action = it }
            for (kind in intArrayOf(MotionEvent.ACTION_DOWN,MotionEvent.ACTION_UP)) {
                val event = MotionEvent.obtain(0,1,kind,4*density,7*density,0)
                view.onTouchEvent(event)
                event.recycle()
            }
            assertEquals("open",action)
        }
    }
}

class RichTextMountTest {
    @Test fun yogaMeasuresRunsAndTouchDispatchesDeclaredAction() {
        val instrument = InstrumentationRegistry.getInstrumentation()
        val ready = java.util.concurrent.CountDownLatch(1)
        val dispatched = java.util.concurrent.CountDownLatch(1)
        lateinit var host: TemplateView
        var action: TemplateActionEvent? = null
        val errors = mutableListOf<String>()
        try {
            instrument.runOnMainSync {
                val context = instrument.targetContext
                host = TemplateView(context,object: TemplateImageLoader {
                    override fun load(url: String, completion: (android.graphics.drawable.Drawable?) -> Unit): TemplateImageLoadTask? = null
                })
                host.layout(0,0,(320 * context.resources.displayMetrics.density).toInt(),1000)
                host.onError = { errors.add(it); ready.countDown() }
                host.onRendered = { ready.countDown() }
                host.registerActionHandler("open") { action = it; dispatched.countDown() }
                host.loadTemplate("""{"template":{"root":{"type":"RichText","id":"caption","style":{"width":96},"props":{"spans":[{"type":"text","text":"Open","action":"open"},{"type":"image","width":20,"height":35,"url":"icon"},{"type":"text","text":" words that wrap to several more lines"}]}}},"data":{}}""")
            }
            assertTrue(ready.await(5,java.util.concurrent.TimeUnit.SECONDS))
            instrument.runOnMainSync {
                assertTrue(errors.toString(),errors.isEmpty())
                assertTrue(host.renderedSize.height > 35)
                val view = host.viewForId("caption") as NativeRichTextView
                val density = view.resources.displayMetrics.density
                for (kind in intArrayOf(MotionEvent.ACTION_DOWN,MotionEvent.ACTION_UP)) {
                    val event = MotionEvent.obtain(0,1,kind,5*density,14*density,0)
                    view.onTouchEvent(event)
                    event.recycle()
                }
            }
            assertTrue(dispatched.await(5,java.util.concurrent.TimeUnit.SECONDS))
            assertEquals("caption",action?.targetID)
            assertEquals("spanPress",action?.eventType)
        } finally {
            instrument.runOnMainSync { host.close() }
        }
    }
}
