package com.templatex.android

import android.graphics.drawable.Drawable
import android.view.MotionEvent
import android.view.View
import android.widget.SeekBar
import android.widget.Switch
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.Assert.*
import org.junit.Test

class NativeControlsTest {
    @Test fun trackingDispatchesQuantizedValuesAndProgrammaticUpdatesStaySilent() {
        val instrumentation = InstrumentationRegistry.getInstrumentation()
        instrumentation.runOnMainSync {
            val context = instrumentation.targetContext
            val density = context.resources.displayMetrics.density
            val loader = object : TemplateImageLoader {
                override fun load(url: String, completion: (Drawable?) -> Unit): TemplateImageLoadTask? = null
            }
            TemplateEngine(context).use { runtime ->
                val toggle = Component.create(RenderNode("toggle", "Switch"), density) as SwitchComponent
                val slider = Component.create(RenderNode("level", "Slider"), density) as SliderComponent
                val divider = Component.create(RenderNode("line", "Divider"), density)
                assertEquals(View::class.java, divider.makeView(context, runtime, loader).javaClass)
                val widget = toggle.makeView(context, runtime, loader) as Switch
                toggle.view = widget
                val changes = mutableListOf<Boolean>()
                toggle.onControlEvent = { _, payload -> changes.add(payload.getBoolean("checked")) }
                toggle.node.typed.apply("Switch", "props", "checked", true)
                toggle.updateComponent(runtime)
                assertTrue(widget.isChecked)
                assertTrue(changes.isEmpty())
                widget.performClick()
                assertEquals(listOf(false), changes)

                val bar = slider.makeView(context, runtime, loader) as SeekBar
                slider.view = bar
                val events = mutableListOf<Pair<String, Double>>()
                slider.onControlEvent = { handle, payload -> events.add(handle to payload.getDouble("value")) }
                for ((name, value) in mapOf("min" to -1.0, "max" to 1.0, "step" to 0.25,
                        "changeAction" to "change", "changeEndAction" to "end")) {
                    slider.node.typed.apply("Slider", "props", name, value)
                }
                slider.updateComponent(runtime)
                assertTrue(events.isEmpty())
                bar.layout(0, 0, 300, 64)
                for (action in listOf(MotionEvent.ACTION_DOWN, MotionEvent.ACTION_UP)) {
                    val event = MotionEvent.obtain(0, 1, action, 225f, 32f, 0)
                    bar.onTouchEvent(event)
                    event.recycle()
                }
                assertTrue(events.any { it.first == "change" })
                assertEquals("end", events.last().first)
                assertEquals(0.0, events.last().second % 0.25, 0.0)
                val count = events.size
                slider.node.typed.apply("Slider", "props", "value", -1.0)
                slider.updateComponent(runtime)
                assertEquals(count, events.size)
                toggle.release()
                slider.release()
            }
        }
    }
}
