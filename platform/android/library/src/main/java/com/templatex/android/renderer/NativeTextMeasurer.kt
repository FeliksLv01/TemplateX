package com.templatex.android

import android.content.Context
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.text.LineBreaker
import android.os.Build
import android.text.Layout
import android.text.StaticLayout
import android.text.TextPaint
import android.text.TextUtils
import android.util.JsonReader
import kotlin.math.ceil
import kotlin.math.floor
import kotlin.math.max

private enum class MeasureField(val wireName: String) {
    TEXT("text"), FONT_SIZE("fontSize"), FONT_WEIGHT("fontWeight"), MAX_LINES("maxLines"), TEXT_ALIGN("textAlign"), LINE_HEIGHT("lineHeight"), LETTER_SPACING("letterSpacing");

    companion object {
        private val byName = entries.associateBy { it.wireName }
        fun decode(name: String) = byName[name]
    }
}

class NativeTextMeasurer private constructor(private val density: Float) {
    constructor(context: Context) : this(context.resources.displayMetrics.density)

    internal companion object {
        // Prefetched Yoga trees require a context-free, stable measurement policy.
        val standard = NativeTextMeasurer(android.content.res.Resources.getSystem().displayMetrics.density)
        fun forContext(context: Context) =
            if (context.resources.displayMetrics.density == standard.density) standard else NativeTextMeasurer(context)
    }

    private data class Key(val spec: TextSpec, val pixels: Int, val mode: Int)
    private data class Entry(val layout: StaticLayout, val width: Float, val height: Float)
    private val cache = object : LinkedHashMap<Key, Entry>(64, 0.75f, true) {
        override fun removeEldestEntry(eldest: MutableMap.MutableEntry<Key, NativeTextMeasurer.Entry>?) = size > 512
    }

    @Synchronized
    private fun entry(spec: TextSpec, width: Float, mode: Int): Entry {
        val pixels = if (mode == 0) -1 else floor(max(0f, width) * density).toInt()
        val key = Key(spec, pixels, mode)
        return cache.getOrPut(key) {
            val layout = build(spec, pixels)
            val measuredWidth = (0 until layout.lineCount).maxOfOrNull { layout.getLineWidth(it) } ?: 0f
            Entry(layout, ceil(measuredWidth) / density, layout.height / density)
        }
    }

    internal fun layout(spec: TextSpec, width: Float, undefined: Boolean = false): StaticLayout =
        entry(spec, width, if (undefined) 0 else 1).layout

    internal fun build(spec: TextSpec, availablePixels: Int, text: CharSequence = spec.text): StaticLayout {
        val paint = TextPaint(TextPaint.ANTI_ALIAS_FLAG).apply {
            textSize = spec.fontSize.toFloat() * this@NativeTextMeasurer.density
            val weight = spec.fontWeight
            typeface = if (Build.VERSION.SDK_INT >= 28) Typeface.create(Typeface.DEFAULT, weight, false)
                       else Typeface.create("sans-serif", if (weight >= 600) Typeface.BOLD else Typeface.NORMAL)
            color = spec.color.takeIf { it.isNotEmpty() }?.let(::txColor) ?: Color.BLACK
            letterSpacing = spec.letterSpacing.toFloat() / spec.fontSize.toFloat()
        }
        val pixels = if (availablePixels < 0) ceil(Layout.getDesiredWidth(text, paint)).toInt()
                     else availablePixels
        val maxLines = spec.maxLines
        return StaticLayout.Builder.obtain(text, 0, text.length, paint, max(1, pixels))
            .setIncludePad(false)
            .setAlignment(when (spec.textAlign) {
                TextAlign.CENTER -> Layout.Alignment.ALIGN_CENTER
                TextAlign.RIGHT -> Layout.Alignment.ALIGN_OPPOSITE
                TextAlign.LEFT -> Layout.Alignment.ALIGN_NORMAL
            })
            .setLineSpacing(if (spec.lineHeight > 0)
                spec.lineHeight.toFloat() * density - paint.fontSpacing else 0f, 1f)
            .setBreakStrategy(LineBreaker.BREAK_STRATEGY_SIMPLE)
            .setHyphenationFrequency(Layout.HYPHENATION_FREQUENCY_NONE)
            .setMaxLines(if (maxLines == 0) Int.MAX_VALUE else maxLines)
            .apply { if (maxLines > 0) setEllipsize(TextUtils.TruncateAt.END) }
            .build()
    }

    private val richSizes = android.util.LruCache<Pair<TextSpec, Int>, Pair<Float,Float>>(128)
    @Synchronized
    internal fun measureRich(spec: TextSpec, width: Float, mode: Int): FloatArray {
        val pixels = if (mode == 0) -1 else floor(width * density).toInt()
        val key = spec to pixels
        val size = richSizes.get(key) ?: run {
            val content = richContent(parseRichSpans(org.json.JSONArray(spec.text)).orEmpty(), density)
            val layout = build(spec, pixels, content)
            val measured = (0 until layout.lineCount).maxOfOrNull { layout.getLineWidth(it) } ?: 0f
            (ceil(measured)/density to if (content.isEmpty()) 0f else layout.height/density).also { richSizes.put(key,it) }
        }
        return floatArrayOf(size.first,size.second)
    }

    fun measure(text: String, fontSize: Float, fontWeight: Int, maxLines: Int, textAlign: String,
        lineHeight: Float, letterSpacing: Float, width: Float, widthMode: Int): FloatArray =
        measure(TextSpec(text, fontSize.toDouble(), fontWeight, maxLines,
            TextAlign.fromWireName(textAlign) ?: TextAlign.LEFT,
            lineHeight.toDouble(), letterSpacing.toDouble(), ""), width, widthMode)

    /** Compatibility for clients that still own a serialized text specification. */
    @Deprecated("Use the typed measure overload")
    @Suppress("UNUSED_PARAMETER")
    fun measure(json: ByteArray, width: Float, widthMode: Int, height: Float, heightMode: Int): FloatArray {
        var text: String? = null
        var size: Double? = null
        var weight: Int? = null
        var lines: Int? = null
        var align = TextAlign.LEFT
        var lineHeight = 0.0
        var spacing = 0.0
        JsonReader(json.inputStream().reader(Charsets.UTF_8)).use { reader ->
            reader.beginObject()
            while (reader.hasNext()) when (MeasureField.decode(reader.nextName())) {
                MeasureField.TEXT -> text = reader.nextString()
                MeasureField.FONT_SIZE -> size = reader.nextDouble()
                MeasureField.FONT_WEIGHT -> weight = reader.nextInt()
                MeasureField.MAX_LINES -> lines = reader.nextInt()
                MeasureField.TEXT_ALIGN -> align = TextAlign.fromWireName(reader.nextString()) ?: TextAlign.LEFT
                MeasureField.LINE_HEIGHT -> lineHeight = reader.nextDouble()
                MeasureField.LETTER_SPACING -> spacing = reader.nextDouble()
                null -> reader.skipValue()
            }
            reader.endObject()
        }
        return measure(TextSpec(requireNotNull(text), requireNotNull(size), requireNotNull(weight),
            requireNotNull(lines), align, lineHeight, spacing, ""), width, widthMode)
    }

    internal fun measure(spec: TextSpec, width: Float, mode: Int): FloatArray {
        if (spec.text.isEmpty()) return floatArrayOf(0f, 0f)
        val entry = entry(spec, width, mode)
        return floatArrayOf(entry.width, entry.height)
    }
}
