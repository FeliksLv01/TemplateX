package com.templatex.demo

import android.os.Looper
import androidx.test.platform.app.InstrumentationRegistry
import com.templatex.android.TXLogging
import com.templatex.android.TXLogLevel
import com.templatex.android.TXTemplateEngine
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicInteger
import java.util.concurrent.atomic.AtomicReference
import org.junit.Assert.*
import org.junit.Test

class LoggingTest {
    private val instrumentation = InstrumentationRegistry.getInstrumentation()

    private fun withRuntime(block: (TXTemplateEngine) -> Unit) {
        lateinit var runtime: TXTemplateEngine
        instrumentation.runOnMainSync { runtime = TXTemplateEngine(instrumentation.targetContext) }
        try { block(runtime) } finally {
            TXLogging.setLogCallback(null)
            instrumentation.runOnMainSync { runtime.close() }
        }
    }

    private fun invalidRegistration(runtime: TXTemplateEngine): CountDownLatch {
        val completed = CountDownLatch(1)
        instrumentation.runOnMainSync {
            runtime.onError = { completed.countDown() }
            runtime.registerComponent("{")
        }
        return completed
    }

    @Test fun throwingLoggerDoesNotInterruptOperationsOrLaterLogs() = withRuntime { runtime ->
        val count = AtomicInteger()
        val level = AtomicReference<TXLogLevel>()
        val message = AtomicReference<String>()
        val onMain = AtomicReference<Boolean>()
        assertTrue(TXLogging.setLogCallback { severity, text ->
            level.set(severity)
            message.set(text)
            onMain.set(Looper.myLooper() == Looper.getMainLooper())
            count.incrementAndGet()
            throw IllegalStateException("host logger failure")
        })
        repeat(2) { assertTrue(invalidRegistration(runtime).await(5, TimeUnit.SECONDS)) }
        assertEquals(2, count.get())
        assertEquals(TXLogLevel.ERROR, level.get())
        assertTrue(message.get().contains("invalid JSON"))
        assertEquals(false, onMain.get())
        val committed = CountDownLatch(1)
        instrumentation.runOnMainSync {
            runtime.onBatch = { committed.countDown() }
            runtime.load("""{"template":{"root":{"id":"root","type":"View"}},"data":{}}""".toByteArray(), 320f)
        }
        assertTrue(committed.await(5, TimeUnit.SECONDS))
    }

    @Test fun replacementKeepsInFlightCallbackAlive() = withRuntime { runtime ->
        val entered = CountDownLatch(1)
        val resume = CountDownLatch(1)
        val finished = CountDownLatch(1)
        val oldCount = AtomicInteger()
        val newCount = AtomicInteger()
        assertTrue(TXLogging.setLogCallback { _, _ ->
            oldCount.incrementAndGet()
            entered.countDown()
            // Deliberately block only in this lifetime regression test.
            if (resume.await(5, TimeUnit.SECONDS)) finished.countDown()
        })
        val operation = invalidRegistration(runtime)
        try {
            assertTrue(entered.await(5, TimeUnit.SECONDS))
            assertTrue(TXLogging.setLogCallback { _, _ -> newCount.incrementAndGet() })
        } finally { resume.countDown() }
        assertTrue(finished.await(5, TimeUnit.SECONDS))
        assertTrue(operation.await(5, TimeUnit.SECONDS))
        assertTrue(invalidRegistration(runtime).await(5, TimeUnit.SECONDS))
        assertEquals(1, oldCount.get())
        assertEquals(1, newCount.get())
        assertTrue(TXLogging.setLogCallback(null))
        assertTrue(invalidRegistration(runtime).await(5, TimeUnit.SECONDS))
        assertEquals(1, newCount.get())
    }

    @Test fun loggerCanUnregisterItself() = withRuntime { runtime ->
        val count = AtomicInteger()
        val disabled = AtomicReference<Boolean>()
        assertTrue(TXLogging.setLogCallback { _, _ ->
            count.incrementAndGet()
            disabled.set(TXLogging.setLogCallback(null))
        })
        repeat(2) { assertTrue(invalidRegistration(runtime).await(5, TimeUnit.SECONDS)) }
        assertEquals(true, disabled.get())
        assertEquals(1, count.get())
    }
}
