package com.templatex.android

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Path
import android.graphics.RectF
import android.os.Build
import android.view.View
import android.view.accessibility.AccessibilityNodeInfo
import kotlin.math.min
import kotlin.math.max
import kotlin.math.roundToInt

internal class CheckBoxComponent(node: RenderNode, border: BorderDrawable, private val density: Float) : Component(node, border) {
    var onChange: ((Boolean) -> Unit)? = null
    override fun makeView(context: Context, runtime: TemplateEngine, imageLoader: TemplateImageLoader): View = NativeCheckBox(context).apply {
        onChange = { checked -> this@CheckBoxComponent.onChange?.invoke(checked) }
    }
    override fun updateEvent(interaction: NodeInteraction, onAction: ((String) -> Unit)?) {
        view?.let { it.isEnabled = !node.typed.checkBoxProperties.disabled; it.invalidate() }
    }
    override fun updateComponent(runtime: TemplateEngine) {
        (view as? NativeCheckBox)?.configure(node.typed.checkBoxProperties, border.widths(), density)
    }
    override fun release() { onChange = null; (view as? NativeCheckBox)?.onChange = null; super.release() }
}

internal class NativeCheckBox(context: Context) : View(context) {
    var onChange: ((Boolean) -> Unit)? = null
    private var parameters: GeneratedCheckBoxProperties? = null
    private val insets = FloatArray(4)
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val circleMark = Path().apply {
        moveTo(0.70976f, 0.40104f)
        cubicTo(0.72372f, 0.38675f, 0.72334f, 0.36396f, 0.70892f, 0.35013f)
        cubicTo(0.6945f, 0.33631f, 0.67149f, 0.33668f, 0.65753f, 0.35097f)
        lineTo(0.44091f, 0.57267f)
        lineTo(0.36203f, 0.49455f)
        cubicTo(0.34784f, 0.48049f, 0.32482f, 0.48049f, 0.31063f, 0.49455f)
        cubicTo(0.29644f, 0.50861f, 0.29644f, 0.5314f, 0.31063f, 0.54546f)
        lineTo(0.41563f, 0.64946f)
        cubicTo(0.42252f, 0.65628f, 0.43189f, 0.66008f, 0.44163f, 0.66f)
        cubicTo(0.45137f, 0.65992f, 0.46068f, 0.65597f, 0.46745f, 0.64904f)
        close()
    }
    private val squareMark = Path().apply {
        moveTo(0.73307f, 0.39004f)
        cubicTo(0.74858f, 0.37417f, 0.74816f, 0.34884f, 0.73213f, 0.33348f)
        cubicTo(0.71611f, 0.31812f, 0.69054f, 0.31853f, 0.67503f, 0.33441f)
        lineTo(0.43434f, 0.58075f)
        lineTo(0.34671f, 0.49394f)
        cubicTo(0.33093f, 0.47832f, 0.30537f, 0.47832f, 0.28959f, 0.49394f)
        cubicTo(0.27382f, 0.50956f, 0.27382f, 0.53489f, 0.28959f, 0.55051f)
        lineTo(0.40626f, 0.66607f)
        cubicTo(0.41391f, 0.67365f, 0.42432f, 0.67787f, 0.43515f, 0.67778f)
        cubicTo(0.44597f, 0.67769f, 0.45631f, 0.67331f, 0.46384f, 0.6656f)
        close()
    }

    init {
        isClickable = true; isFocusable = true
        importantForAccessibility = IMPORTANT_FOR_ACCESSIBILITY_YES
        setOnClickListener { parameters?.let { p -> if (isEnabled) onChange?.invoke(p.indeterminate || !p.checked) } }
    }
    fun configure(p: GeneratedCheckBoxProperties, border: FloatArray, density: Float) {
        parameters = p; isEnabled = !p.disabled
        contentDescription = p.description.ifEmpty { "CheckBox" }
        if (Build.VERSION.SDK_INT >= 30) stateDescription = if (p.indeterminate) "半选" else if (p.checked) "已选中" else "未选中"
        for (i in 0..3) insets[i] = border[i] + p.padding.toFloat() * density
        invalidate()
    }
    override fun onInitializeAccessibilityNodeInfo(info: AccessibilityNodeInfo) {
        super.onInitializeAccessibilityNodeInfo(info)
        info.className = "android.widget.CheckBox"
        info.isCheckable = true
        info.isChecked = parameters?.checked == true
    }
    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        val p = parameters ?: return
        val density = resources.displayMetrics.density
        val side = max(0f, min(20f*density, min(width-insets[1]-insets[3], height-insets[0]-insets[2])))
        if (side == 0f) return
        val left = insets[3]+(width-insets[1]-insets[3]-side)/2
        val top = insets[0]+(height-insets[0]-insets[2]-side)/2
        val selected = p.checked || p.indeterminate
        val square = p.shape == CheckBoxShape.SQUARE
        val line = if (selected) 0f else side * if (square) .08335f else .075f
        fun color(value: String, fallback: String, opacity: Float = 1f) {
            paint.color = txColor(value.ifEmpty { fallback })
            paint.alpha = (Color.alpha(paint.color) * opacity).roundToInt()
        }
        val opacity = if (!isEnabled && selected) .3f else 1f
        val radius = max(0f, side*(if(square) .177778f else .5f)-line/2)
        val rect = RectF(left+line/2, top+line/2, left+side-line/2, top+side-line/2)
        paint.style = Paint.Style.FILL
        if (selected || !isEnabled) {
            color(if(selected) p.checkedColor else p.disabledFillColor, if(selected) "#3077F1" else "#F2F2F2", opacity)
            canvas.drawRoundRect(rect, radius, radius, paint)
        }
        if (!selected) {
            color(p.uncheckedBorderColor,"#CCCCCC"); paint.style = Paint.Style.STROKE; paint.strokeWidth = line
            canvas.drawRoundRect(rect, radius, radius, paint)
        } else {
            color(p.checkmarkColor,"#FFFFFF",opacity); paint.style = Paint.Style.FILL
            if (p.indeterminate) {
                val h = side * if(square) .0888f else .08f
                val x = left + side * if(square) .2333f else .26f
                val y = top + side * if(square) .4556f else .46f
                val w = side * if(square) .5334f else .48f
                canvas.drawRoundRect(RectF(x,y,x+w,y+h),h/2,h/2,paint)
            } else {
                canvas.save(); canvas.translate(left,top); canvas.scale(side,side)
                canvas.drawPath(if(square) squareMark else circleMark,paint); canvas.restore()
            }
        }
    }
}
