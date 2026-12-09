package com.templatex.android

import android.content.Context
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Typeface
import android.graphics.drawable.Drawable
import android.text.SpannableStringBuilder
import android.text.Spanned
import android.text.StaticLayout
import android.text.TextPaint
import android.text.style.*
import android.view.MotionEvent
import android.view.View
import org.json.JSONArray
import kotlin.math.ceil
import kotlin.math.max
import kotlin.math.min

internal enum class RichSpanKind { TEXT, IMAGE }
internal enum class SpanAlignment(val wireName: String) {
    BASELINE("baseline"), TOP("top"), CENTER("center"), BOTTOM("bottom");

    companion object {
        private val byName = entries.associateBy { it.wireName }
        fun decode(name: String) = byName[name] ?: BASELINE
    }
}

data class RichSpan(
    val text: String, val url: String?, val width: Double, val height: Double,
    val align: String, val left: Double, val right: Double, val action: String?,
    val color: String?, val background: String?, val radius: Double, val size: Double?,
    val weight: Int?, val italic: Boolean, val underline: Boolean, val strike: Boolean
) {
    internal val kind = if (url == null) RichSpanKind.TEXT else RichSpanKind.IMAGE
    internal val verticalAlignment = SpanAlignment.decode(align)
}

internal fun parseRichSpans(value: Any?): List<RichSpan>? {
    val array = value as? JSONArray ?: return null
    return List(array.length()) { index ->
        val item = array.getJSONObject(index)
        RichSpan(item.optString("text"), item.opt("url") as? String,
            item.optDouble("width", 0.0), item.optDouble("height", 0.0), item.optString("align", "baseline"),
            item.optDouble("marginLeft", 0.0), item.optDouble("marginRight", 0.0), item.opt("action") as? String,
            item.opt("color") as? String, item.opt("backgroundColor") as? String, item.optDouble("borderRadius", 0.0),
            (item.opt("fontSize") as? Number)?.toDouble(), (item.opt("fontWeight") as? Number)?.toInt(),
            item.optBoolean("italic"), item.optBoolean("underline"), item.optBoolean("strikethrough"))
    }
}

private class InlineImage(val span: RichSpan, density: Float) : ReplacementSpan() {
    var drawable: Drawable? = null
    private val width = ceil(span.width * density).toInt()
    private val height = ceil(span.height * density).toInt()
    private val left = ceil(span.left * density).toInt()
    private val right = ceil(span.right * density).toInt()
    private fun top(paint: Paint): Int = when (span.verticalAlignment) {
        SpanAlignment.CENTER -> (paint.fontMetricsInt.ascent + paint.fontMetricsInt.descent - height) / 2
        SpanAlignment.TOP -> paint.fontMetricsInt.ascent
        SpanAlignment.BOTTOM -> paint.fontMetricsInt.descent - height
        SpanAlignment.BASELINE -> -height
    }
    override fun getSize(paint: Paint, text: CharSequence, start: Int, end: Int, fm: Paint.FontMetricsInt?): Int {
        fm?.apply {
            ascent = min(ascent, top(paint)); descent = max(descent, top(paint) + height)
            top = min(top, ascent); bottom = max(bottom, descent)
        }
        return left + width + right
    }
    override fun draw(c: Canvas, text: CharSequence, start: Int, end: Int, x: Float, top: Int, y: Int, bottom: Int, p: Paint) {
        drawable?.let {
            val l = x.toInt() + left
            val t = y + top(p)
            it.setBounds(l, t, l + width, t + height)
            it.draw(c)
        }
    }
}

private class Capsule(private val color: Int, private val radius: Float) : ReplacementSpan() {
    override fun getSize(p: Paint, text: CharSequence, start: Int, end: Int, fm: Paint.FontMetricsInt?): Int {
        fm?.let { p.getFontMetricsInt(it) }
        return ceil(p.measureText(text, start, end)).toInt()
    }
    override fun draw(c: Canvas, text: CharSequence, start: Int, end: Int, x: Float, top: Int, y: Int, bottom: Int, p: Paint) {
        val fill = Paint(p).apply { this.color = this@Capsule.color }
        c.drawRoundRect(x, y + p.ascent(), x + p.measureText(text, start, end), y + p.descent(), radius, radius, fill)
        c.drawText(text, start, end, x, y.toFloat(), p)
    }
}
private class SpanTypeface(private val weight: Int?, private val italic: Boolean) : MetricAffectingSpan() {
    private fun apply(paint: TextPaint) {
        val base = paint.typeface ?: Typeface.DEFAULT
        paint.typeface = if (android.os.Build.VERSION.SDK_INT >= 28) {
            Typeface.create(base, (weight ?: base.weight).coerceIn(1, 1000), italic || base.isItalic)
        } else {
            val bold = weight?.let { it >= 600 } ?: base.isBold
            val style = when {
                bold && (italic || base.isItalic) -> Typeface.BOLD_ITALIC
                bold -> Typeface.BOLD
                italic || base.isItalic -> Typeface.ITALIC
                else -> Typeface.NORMAL
            }
            Typeface.create(base, style)
        }
    }
    override fun updateMeasureState(paint: TextPaint) = apply(paint)
    override fun updateDrawState(paint: TextPaint) = apply(paint)
}

private data class SpanAction(val name: String)
internal fun richContent(spans: List<RichSpan>, density: Float): SpannableStringBuilder {
    val content = SpannableStringBuilder()
    for (span in spans) {
        val start = content.length
        content.append(if (span.kind == RichSpanKind.TEXT) span.text else "\uFFFC")
        if (content.length == start) continue
        fun add(attribute: Any) = content.setSpan(attribute, start, content.length, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE)
        if (span.kind == RichSpanKind.IMAGE) add(InlineImage(span, density)) else {
            span.color?.let { add(ForegroundColorSpan(txColor(it))) }
            span.size?.let { add(AbsoluteSizeSpan(ceil(it * density).toInt())) }
            if (span.weight != null || span.italic)
                add(if (span.weight == null) StyleSpan(Typeface.ITALIC) else SpanTypeface(span.weight,span.italic))
            if (span.underline) add(UnderlineSpan())
            if (span.strike) add(StrikethroughSpan())
            span.background?.let { add(if (span.radius > 0) Capsule(txColor(it), (span.radius * density).toFloat()) else BackgroundColorSpan(txColor(it))) }
        }
        span.action?.let { add(SpanAction(it)) }
    }
    return content
}

internal class NativeRichTextView(context: Context, private val loader: TemplateImageLoader,
    private val measurer: NativeTextMeasurer) : View(context) {
    private class ImageRequest(var task: TemplateImageLoadTask? = null, var drawable: Drawable? = null)
    private val requests = mutableMapOf<String, ImageRequest>()
    private var spans: List<RichSpan>? = null
    private var content = SpannableStringBuilder()
    private var layout: StaticLayout? = null
    var clipBorder: BorderDrawable? = null
    private var insetX = 0f
    private var insetY = 0f
    private var pressedAction: SpanAction? = null
    var onSpan: ((String) -> Unit)? = null
    fun configure(p: GeneratedRichTextProperties, width: Double, border: FloatArray) {
        val density = resources.displayMetrics.density
        if (spans != p.spans) {
            spans = p.spans
            pressedAction = null
            content = richContent(spans.orEmpty(), density)
            val images = content.getSpans(0, content.length, InlineImage::class.java)
                .groupBy { requireNotNull(it.span.url) }
            for (url in requests.keys - images.keys) requests.remove(url)?.task?.cancel()
            for ((url, runs) in images) {
                val retained = requests[url]
                if (retained != null) {
                    runs.forEach { it.drawable = retained.drawable }
                    continue
                }
                val request = ImageRequest()
                requests[url] = request
                request.task = loader.load(url) { drawable ->
                    if (requests[url] === request) {
                        request.drawable = drawable
                        content.getSpans(0, content.length, InlineImage::class.java)
                            .filter { it.span.url == url }.forEach { it.drawable = drawable }
                        invalidate()
                    }
                }
            }
        }
        val padding = p.padding.toFloat() * density
        insetX = padding + border[3]
        insetY = padding + border[0]
        val pixels = (width * density - 2 * padding - border[1] - border[3]).toInt().coerceAtLeast(1)
        layout = measurer.build(TextSpec("",p.fontSize,p.fontWeight,p.maxLines,p.textAlign,p.lineHeight,p.letterSpacing,p.color),pixels,content)
        contentDescription = content.toString()
        invalidate()
    }
    fun reset() {
        spans = null
        content = SpannableStringBuilder()
        val obsolete = requests.values.toList()
        requests.clear()
        obsolete.forEach { it.task?.cancel() }
        pressedAction = null
        layout = null
    }
    override fun onDraw(canvas: Canvas) {
        canvas.save()
        clipBorder?.let { canvas.clipPath(it.clipPath(width.toFloat(),height.toFloat())) }
        canvas.translate(insetX,insetY)
        layout?.draw(canvas)
        canvas.restore()
    }
    private fun hit(x: Float, y: Float): SpanAction? {
        val l = layout ?: return null
        if (y < 0 || y >= l.height || content.isEmpty()) return null
        val line = l.getLineForVertical(y.toInt())
        if (x < l.getLineLeft(line) || x >= l.getLineRight(line)) return null
        val cursor = l.getOffsetForHorizontal(line,x)
        val offset = if (cursor > 0 && ((x < l.getPrimaryHorizontal(cursor)) != l.isRtlCharAt((cursor-1).coerceAtLeast(0)))) cursor-1 else cursor
        if (l.getEllipsisCount(line)>0 && offset >= l.getLineStart(line)+l.getEllipsisStart(line)) return null
        return content.getSpans(offset, min(offset+1,content.length), SpanAction::class.java).firstOrNull { offset < content.getSpanEnd(it) }
    }
    override fun onTouchEvent(event: MotionEvent): Boolean {
        val hit = hit(event.x-insetX,event.y-insetY)
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN -> { pressedAction = hit; if (hit != null) return true }
            MotionEvent.ACTION_UP -> if (pressedAction != null) {
                val action = pressedAction
                pressedAction = null
                if (action != null && action === hit) onSpan?.invoke(action.name)
                return true
            }
            MotionEvent.ACTION_CANCEL -> pressedAction = null
        }
        return pressedAction != null || super.onTouchEvent(event)
    }
}

internal class RichTextComponent(node: RenderNode, border: BorderDrawable) : Component(node,border) {
    override fun makeView(context: Context,runtime: TemplateEngine,imageLoader: TemplateImageLoader): View =
        NativeRichTextView(context,imageLoader,runtime.textMeasurer).apply {
            onSpan = { action -> runtime.dispatch("span:" + node.id, org.json.JSONObject().put("action",action).toString()) }
        }
    override fun updateComponent(runtime: TemplateEngine) {
        (view as? NativeRichTextView)?.configure(node.typed.richTextProperties,node.width,border.widths())
    }
    override fun release() {
        (view as? NativeRichTextView)?.apply { reset(); onSpan = null }
        super.release()
    }
}
