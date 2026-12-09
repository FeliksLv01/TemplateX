package com.templatex.android

import android.content.Context
import android.content.res.ColorStateList
import android.view.View
import android.widget.SeekBar
import android.widget.Switch
import kotlin.math.floor
import kotlin.math.roundToInt
import org.json.JSONObject

internal abstract class ControlComponent(node: RenderNode, border: BorderDrawable) : Component(node, border) {
    var onControlEvent: ((String, JSONObject) -> Unit)? = null

    override fun updateEvent(interaction: NodeInteraction, onAction: ((String) -> Unit)?) {
        view?.isEnabled = !node.typed.disabled
    }

    override fun release() {
        onControlEvent = null
        super.release()
    }
}

internal class SwitchComponent(node: RenderNode, border: BorderDrawable) : ControlComponent(node, border) {
    private var updating = false
    private var defaultTrack: ColorStateList? = null
    private var defaultThumb: ColorStateList? = null

    override fun makeView(context: Context, runtime: TemplateEngine, imageLoader: TemplateImageLoader): View =
        Switch(context).apply {
            defaultTrack = trackTintList
            defaultThumb = thumbTintList
            setOnCheckedChangeListener { _, checked ->
                if (!updating && isEnabled) onControlEvent?.invoke(node.typed.changeAction, JSONObject().put("checked", checked))
            }
        }

    override fun updateComponent(runtime: TemplateEngine) {
        val control = view as? Switch ?: return
        val p = node.typed.switchProperties
        updating = true
        try { control.isChecked = p.checked } finally { updating = false }
        control.contentDescription = p.description
        val checked = intArrayOf(android.R.attr.state_checked)
        val off = intArrayOf()
        control.trackTintList = if (p.onColor.isEmpty() && p.offColor.isEmpty()) defaultTrack else ColorStateList(
            arrayOf(checked, off),
            intArrayOf(p.onColor.takeIf { it.isNotEmpty() }?.let(::txColor) ?: defaultTrack?.getColorForState(checked, 0) ?: 0xff3077f1.toInt(),
                p.offColor.takeIf { it.isNotEmpty() }?.let(::txColor) ?: defaultTrack?.defaultColor ?: 0xffcccccc.toInt())
        )
        control.thumbTintList = tint(p.thumbColor) ?: defaultThumb
    }

    override fun release() {
        (view as? Switch)?.setOnCheckedChangeListener(null)
        super.release()
    }
}

private fun tint(color: String): ColorStateList? = color.takeIf { it.isNotEmpty() }?.let { ColorStateList.valueOf(txColor(it)) }

/** SeekBar positions are integers. A stepped range uses one tick per legal
 * value where possible, including a final tick below an unaligned maximum. */
internal class SliderRange(private val min: Double, max: Double, private val step: Double?) {
    private val span = (max - min).coerceAtLeast(0.0)
    private val steps = step?.let { floor(span / it + 1e-10) }?.takeIf { it.isFinite() }
    val ticks = steps?.coerceIn(1.0, Int.MAX_VALUE.toDouble())?.toInt() ?: 1000000

    fun valueAt(progress: Int): Double {
        val fraction = progress.toDouble() / ticks
        return if (step == null || steps == null) min + fraction * span
            else min + floor(fraction * steps + 0.5) * step
    }

    fun progressAt(value: Double): Int {
        if (span == 0.0 || steps == 0.0) return 0
        val offset = (value - min).coerceIn(0.0, span)
        val fraction = if (step == null || steps == null) offset / span else floor(offset / step + 0.5) / steps
        return (fraction.coerceIn(0.0, 1.0) * ticks).roundToInt()
    }
}

internal class SliderComponent(node: RenderNode, border: BorderDrawable) : ControlComponent(node, border) {
    private var active: ColorStateList? = null
    private var inactive: ColorStateList? = null
    private var thumb: ColorStateList? = null

    private var range = SliderRange(0.0, 100.0, null)

    override fun makeView(context: Context, runtime: TemplateEngine, imageLoader: TemplateImageLoader): View =
        SeekBar(context).apply {
            active = progressTintList
            inactive = progressBackgroundTintList
            this@SliderComponent.thumb = thumbTintList
            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                override fun onProgressChanged(bar: SeekBar, progress: Int, fromUser: Boolean) {
                    if (fromUser && bar.isEnabled) onControlEvent?.invoke(node.typed.changeAction, JSONObject().put("value", range.valueAt(bar.progress)))
                }
                override fun onStartTrackingTouch(bar: SeekBar) {}
                override fun onStopTrackingTouch(bar: SeekBar) {
                    if (bar.isEnabled) onControlEvent?.invoke(node.typed.changeEndAction, JSONObject().put("value", range.valueAt(bar.progress)))
                }
            })
        }

    override fun updateComponent(runtime: TemplateEngine) {
        val bar = view as? SeekBar ?: return
        val p = node.typed.sliderProperties
        range = SliderRange(p.min, p.max, p.step)
        bar.max = range.ticks
        bar.progress = range.progressAt(p.value)
        bar.contentDescription = p.description
        bar.progressTintList = tint(p.activeTrackColor) ?: active
        bar.progressBackgroundTintList = tint(p.inactiveTrackColor) ?: inactive
        bar.thumbTintList = tint(p.thumbColor) ?: thumb
    }

    override fun release() {
        (view as? SeekBar)?.setOnSeekBarChangeListener(null)
        super.release()
    }
}

internal class DividerComponent(node: RenderNode, border: BorderDrawable) : Component(node, border) {
    override fun makeView(context: Context, runtime: TemplateEngine, imageLoader: TemplateImageLoader) = View(context)
}
