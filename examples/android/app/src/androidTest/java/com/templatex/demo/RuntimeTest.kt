package com.templatex.demo

import android.os.Looper
import android.content.Intent
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.Test
import org.junit.Assert.*
import com.templatex.android.Runtime
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicReference
import org.json.JSONObject

class RuntimeTest {
    private val instrumentation = InstrumentationRegistry.getInstrumentation()
    private val document = """{"template":{"root":{"id":"root","type":"Column","children":[
        {"id":"text","type":"Text","props":{"text":"${'$'}{data.title}"}},
        {"id":"button","type":"Button","props":{"text":"edit"},"events":{"press":{"action":"set","params":{"title":"${'$'}{concat(data.title,event.payload.suffix)}"}}}}
        ]}},"data":{"title":"initial"}}"""

    @Test fun testAsyncOrderAndCloseFromCallback() {
        val first = CountDownLatch(1)
        val final = CountDownLatch(1)
        val failure = AtomicReference<String>()
        var runtime: Runtime? = null
        var event = ""
        instrumentation.runOnMainSync {
            runtime = Runtime(instrumentation.targetContext).apply {
                onError = { failure.set(it); first.countDown(); final.countDown() }
                onSnapshot = { snapshot ->
                    if (Looper.myLooper() != Looper.getMainLooper()) failure.set("callback is not on UI")
                    val nodes = snapshot.getJSONArray("nodes")
                    event = nodes.getJSONObject(2).getString("action")
                    first.countDown()
                }
                load(document.toByteArray(), 320f)
            }
        }
        try {
            assertTrue(first.await(5, TimeUnit.SECONDS))
            assertNull(failure.get())
            instrumentation.runOnMainSync {
                runtime!!.onSnapshot = { snapshot ->
                    if (snapshot.getLong("revision") == 3L) {
                        if (snapshot.getJSONArray("nodes").getJSONObject(1).getString("text") != "latest!") failure.set("event used stale state")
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
                Runtime(instrumentation.targetContext).apply {
                    onSnapshot = { failure.set("callback after close") }
                    load(document.toByteArray(), 320f)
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

    @Test fun testOperationErrorIsNotCoalescedWithVisualSnapshot() {
        val loaded = CountDownLatch(1)
        val failed = CountDownLatch(1)
        val message = AtomicReference<String>()
        var runtime: Runtime? = null
        instrumentation.runOnMainSync {
            runtime = Runtime(instrumentation.targetContext).apply {
                onSnapshot = { loaded.countDown() }
                onError = { message.set(it); failed.countDown() }
                load(document.toByteArray(), 390f)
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
