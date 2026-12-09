package com.templatex.android

import android.graphics.drawable.Drawable
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.Assert.*
import org.junit.Test
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit

class TemplateServiceCenterTest {
    private class Loader : TemplateImageLoader {
        val requests = mutableListOf<TemplateImageRequest>()
        override fun load(url: String, completion: (Drawable?) -> Unit): TemplateImageLoadTask? =
            error("Expected a typed request")

        override fun load(request: TemplateImageRequest, completion: (Drawable?) -> Unit): TemplateImageLoadTask? {
            requests.add(request)
            return null
        }
    }

    @Test fun registrationOverridesMetricsAndReset() {
        val instrument = InstrumentationRegistry.getInstrumentation()
        val global = Loader()
        val local = Loader()
        val loads = CountDownLatch(2)
        val update = CountDownLatch(1)
        val errors = mutableListOf<String>()
        val views = mutableListOf<TemplateView>()
        try {
            instrument.runOnMainSync {
                TemplateServiceCenter.registerImageLoader(global)
                assertTrue(TemplateServiceCenter.registerLogger(TemplateLogcatLogService()))
                TemplateServiceCenter.registerMonitor(object : TemplateMonitorService {
                    override fun onMetric(name: String, durationMs: Double, tags: Map<String, String>) {
                        assertTrue(durationMs >= 0)
                        if (name == "template.load") loads.countDown()
                        if (name == "template.update") update.countDown()
                    }
                    override fun onError(domain: String, message: String, context: Map<String, String>) {
                        errors.add(domain)
                    }
                })
                views.add(TemplateView(instrument.targetContext))
                views.add(TemplateView(instrument.targetContext, local))
                views.first().updateData("{}")
                for (view in views) {
                    view.layout(0, 0, 320, 200)
                    view.loadTemplate("""{"template":{"root":{"id":"image","type":"Image","props":{"src":"${'$'}{data.url}"},
                        "style":{"height":40}}},"data":{"url":"one"}}""")
                }
            }
            assertTrue(loads.await(5, TimeUnit.SECONDS))
            instrument.runOnMainSync { views.first().updateData("""{"url":"two"}""") }
            assertTrue(update.await(5, TimeUnit.SECONDS))
            instrument.runOnMainSync {
                assertEquals(listOf("one", "two"), global.requests.map { it.url })
                assertEquals(listOf("one"), local.requests.map { it.url })
                assertTrue(local.requests.single().targetWidthPx > 0)
                assertTrue(local.requests.single().targetHeightPx > 0)
                assertEquals(listOf("render"), errors)
            }
        } finally {
            instrument.runOnMainSync {
                views.forEach { it.close() }
                TemplateServiceCenter.reset()
            }
        }
        assertNull(TemplateServiceCenter.imageLoader)
        assertNull(TemplateServiceCenter.logger)
        assertNull(TemplateServiceCenter.monitor)
    }
}
