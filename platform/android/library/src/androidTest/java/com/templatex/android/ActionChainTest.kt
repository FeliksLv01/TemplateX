package com.templatex.android

import android.graphics.drawable.Drawable
import android.os.Looper
import androidx.test.platform.app.InstrumentationRegistry
import org.json.JSONObject
import org.junit.Assert.*
import org.junit.Test
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit

class ActionChainTest {
    @Test fun rowPressAndLongClickDeliverInOrderOnMainThread() {
        val instrument = InstrumentationRegistry.getInstrumentation()
        val ready = CountDownLatch(1)
        val delivered = CountDownLatch(1)
        val events = mutableListOf<TemplateActionEvent>()
        val errors = mutableListOf<String>()
        val id = "rows/a/button"
        lateinit var view: TemplateView
        val loader = object : TemplateImageLoader {
            override fun load(url: String, completion: (Drawable?) -> Unit): TemplateImageLoadTask? = null
        }
        try {
            instrument.runOnMainSync {
                view = TemplateView(instrument.targetContext, loader)
                view.layout(0, 0, (320 * view.resources.displayMetrics.density).toInt(), 400)
                view.onError = { errors.add(it); ready.countDown(); delivered.countDown() }
                view.onRendered = { if (view.viewForId(id) != null) ready.countDown() }
                view.onAction = {
                    if (Looper.myLooper() != Looper.getMainLooper()) errors.add("Callback outside main thread")
                    events.add(it)
                }
                view.registerActionHandler("menu") { delivered.countDown() }
                view.loadTemplate("""
                    {"template":{"root":{"id":"rows","type":"List","props":{"items":"${'$'}{data.rows}"},
                    "template":{"id":"button","type":"Button","props":{"text":"${'$'}{item.title}"},"events":{
                      "press":{"actions":[{"type":"setState","params":{"selected":"${'$'}{item.title}"}},
                        {"type":"track","params":{"title":"${'$'}{data.selected}","index":"${'$'}{index}"}}]},
                      "longPress":{"actions":[{"type":"menu","params":{"title":"${'$'}{item.title}","index":"${'$'}{index}"}}]}}}}},
                    "data":{"rows":[{"id":"a","title":"Old"}]}}
                """.trimIndent())
            }
            assertTrue(ready.await(5, TimeUnit.SECONDS))
            instrument.runOnMainSync {
                assertTrue(errors.toString(), errors.isEmpty())
                val button = requireNotNull(view.viewForId(id))
                view.updateData("""{"rows":[{"id":"b","title":"First"},{"id":"a","title":"New"}]}""")
                // The engine processes these inputs after the data patch.
                assertTrue(button.performClick())
                assertTrue(button.performLongClick())
            }
            assertTrue(delivered.await(5, TimeUnit.SECONDS))
            assertTrue(errors.toString(), errors.isEmpty())
            assertEquals(listOf("press" to "track", "longPress" to "menu"), events.map { it.eventType to it.type })
            for (event in events) {
                assertEquals(id, event.targetID)
                val params = JSONObject(event.paramsJSON)
                assertEquals("New", params.getString("title"))
                assertEquals(1, params.getInt("index"))
            }
        } finally {
            instrument.runOnMainSync { view.close() }
        }
    }
}
