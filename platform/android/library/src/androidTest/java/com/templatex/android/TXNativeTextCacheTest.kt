package com.templatex.android

import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Typeface
import android.text.Layout
import android.text.StaticLayout
import android.text.TextPaint
import android.text.TextUtils
import kotlin.math.floor
import org.json.JSONObject
import org.junit.Assert.*
import org.junit.Test
import androidx.test.platform.app.InstrumentationRegistry
import java.util.concurrent.Executors

class TXNativeTextCacheTest {
    @Test fun layoutReuseIsBoundedAndThreadSafe() {
        val measurer = TXNativeTextMeasurer(InstrumentationRegistry.getInstrumentation().targetContext)
        val spec = TXTextSpec("Text", 15.0, 400, 2, "right", 18.0, 0.5, "")
        val layout = measurer.layout(spec, 100f)
        val workers = Executors.newFixedThreadPool(4)
        try {
            val results = List(20) { workers.submit<android.text.StaticLayout> { measurer.layout(spec, 100f) } }
            results.forEach { assertSame(layout, it.get()) }
        } finally { workers.shutdown() }
        assertNotSame(layout, measurer.layout(spec.copy(color = "#ff0000"), 100f))
        assertNotSame(layout, measurer.layout(spec, 99f))
        repeat(512) { measurer.layout(spec.copy(text = it.toString()), 100f) }
        assertNotSame(layout, measurer.layout(spec, 100f))
    }

    @Test fun cachedTextDrawMatchesStaticLayoutWithInsetsAndEllipsis() {
        val instrument = InstrumentationRegistry.getInstrumentation()
        instrument.runOnMainSync {
            val context = instrument.targetContext
            val density = context.resources.displayMetrics.density
            val measurer = TXNativeTextMeasurer(context)
            val view = TXNativeTextView(context, measurer)
            val border = TXGeneratedNodeProperties().apply {
                apply("Text", "style", "borderLeftWidth", 3.0)
                apply("Text", "style", "borderRightWidth", 1.0)
                apply("Text", "style", "borderTopWidth", 2.0)
            }
            view.borderDrawable = TXBorderDrawable(density).also { it.configure(border) }
            val text = "Text layout, 换行 and ellipsis. ".repeat(12)
            val spec = JSONObject().put("text", text).put("fontSize", 15).put("fontWeight", 400)
                .put("maxLines", 2).put("textAlign", "right").put("padding", 4).put("width", 140)
                .put("lineHeight", 22).put("letterSpacing", 0.5).put("color", "#2255aa")
            view.configure(spec)
            view.configure(spec)
            val width = (140 * density).toInt()
            val height = (80 * density).toInt()
            view.layout(0, 0, width, height)
            val rendered = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888)
            view.draw(Canvas(rendered))
            val paint = TextPaint(TextPaint.ANTI_ALIAS_FLAG).apply {
                textSize = 15 * density
                typeface = if (android.os.Build.VERSION.SDK_INT >= 28) Typeface.create(Typeface.DEFAULT, 400, false)
                    else Typeface.create("sans-serif", Typeface.NORMAL)
                color = Color.rgb(0x22, 0x55, 0xaa)
                letterSpacing = 0.5f / 15
            }
            val reference = StaticLayout.Builder.obtain(text, 0, text.length, paint, floor(128 * density).toInt())
                .setIncludePad(false).setAlignment(Layout.Alignment.ALIGN_OPPOSITE)
                .setLineSpacing(22 * density - paint.fontSpacing, 1f)
                .setBreakStrategy(Layout.BREAK_STRATEGY_SIMPLE)
                .setHyphenationFrequency(Layout.HYPHENATION_FREQUENCY_NONE)
                .setMaxLines(2).setEllipsize(TextUtils.TruncateAt.END).build()
            val expected = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888)
            assertTrue(reference.getEllipsisCount(1) > 0)
            reference.draw(Canvas(expected).apply { translate(7 * density, 6 * density) })
            assertTrue(rendered.sameAs(expected))
            assertEquals(text, view.contentDescription)
        }
    }
}
