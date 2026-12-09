package com.templatex.android

import android.content.Context
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.os.Build
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import org.json.JSONObject
import kotlin.math.roundToInt

internal open class Component(val node: RenderNode, val border: BorderDrawable) {
    var exposedToHost = false
    var view: View? = null
    var mountView: ShadowFrameLayout? = null

    open fun makeView(context: Context, runtime: TemplateEngine, imageLoader: TemplateImageLoader): View =
        ClipFrameLayout(context).apply { clipChildren = false; clipToPadding = false }

    open val childContainer: android.view.ViewGroup? get() = view as? android.view.ViewGroup
    var childBounds: (() -> List<android.graphics.Rect>)? = null

    open fun updateComponent(runtime: TemplateEngine) {}

    fun update(runtime: TemplateEngine, styler: ViewStyler, interaction: NodeInteraction, onAction: ((String) -> Unit)?) {
        val view = view ?: return
        updateEvent(interaction, onAction)
        styler.apply(this, view)
        updateComponent(runtime)
    }

    open fun updateEvent(interaction: NodeInteraction, onAction: ((String) -> Unit)?) {
        val view = view ?: return
        interaction.update(node, view)
        if (view is Button) view.isEnabled = !node.typed.buttonProperties.disabled && (onAction != null || node.event.isNotEmpty() || node.longPressEvent.isNotEmpty())
    }

    open fun resetReusableView() {
        (view as? ClipFrameLayout)?.apply {
            removeAllViews()
            borderDrawable = null
            clipsContent = false
        }
    }

    open fun release() {
        view?.setOnClickListener(null)
        view?.isClickable = false
        mountView?.let { mount ->
            (mount.parent as? android.view.ViewGroup)?.removeView(mount)
            view?.let(mount::removeView)
        }
    }

    companion object {
        fun create(node: RenderNode, density: Float): Component {
            val border = BorderDrawable(density)
            return when (node.componentType) {
                ComponentType.RICH_TEXT -> RichTextComponent(node, border)
                ComponentType.TEXT -> TextComponent(node, border)
                ComponentType.IMAGE -> ImageComponent(node, border)
                ComponentType.DIVIDER -> DividerComponent(node, border)
                ComponentType.SWITCH -> SwitchComponent(node, border)
                ComponentType.SLIDER -> SliderComponent(node, border)
                ComponentType.CHECK_BOX -> CheckBoxComponent(node, border, density)
                ComponentType.TEXT_FIELD -> TextFieldComponent(node, border, density)
                ComponentType.BUTTON -> ButtonComponent(node, border, density)
                ComponentType.CARD -> CardComponent(node, border)
                ComponentType.LIST -> ListComponent(node, border, density)
                ComponentType.SCROLL -> ScrollComponent(node, border)
                ComponentType.TABS -> TabsComponent(node, border, density)
                ComponentType.VIEW, ComponentType.ROW, ComponentType.COLUMN -> Component(node, border)
                else -> CustomComponent(node, border)
            }
        }
    }
}

private class TextComponent(node: RenderNode, border: BorderDrawable) : Component(node, border) {
    override fun makeView(context: Context, runtime: TemplateEngine, imageLoader: TemplateImageLoader): View =
        NativeTextView(context, runtime.textMeasurer)

    override fun resetReusableView() { (view as? NativeTextView)?.reset() }

    override fun updateComponent(runtime: TemplateEngine) {
        (view as? NativeTextView)?.configure(node.typed.textProperties, node.width.toFloat(), border.widths())
    }
}

internal class ImageComponent(node: RenderNode, border: BorderDrawable) : Component(node, border) {
    var onLoad: ((String, Int, Int) -> Unit)? = null
    var onError: ((String) -> Unit)? = null

    override fun makeView(context: Context, runtime: TemplateEngine, imageLoader: TemplateImageLoader): View =
        NativeImageView(context, imageLoader).apply { rendererOwned = true }

    override fun updateComponent(runtime: TemplateEngine) {
        (view as? NativeImageView)?.apply {
            onLoad = { url, width, height -> this@ImageComponent.onLoad?.invoke(url, width, height) }
            onError = { url -> this@ImageComponent.onError?.invoke(url) }
            val size = mountView?.layoutParams
            configure(node.typed.imageProperties, size?.width?.coerceAtLeast(0) ?: width,
                size?.height?.coerceAtLeast(0) ?: height)
        }
    }

    override fun resetReusableView() {
        (view as? NativeImageView)?.apply {
            borderDrawable = null
            clipsContent = true
        }
    }

    override fun release() {
        (view as? NativeImageView)?.apply {
            onLoad = null
            onError = null
            release()
        }
        super.release()
    }
}

private class ButtonComponent(node: RenderNode, border: BorderDrawable, private val density: Float) : Component(node, border) {
    override fun makeView(context: Context, runtime: TemplateEngine, imageLoader: TemplateImageLoader): View = Button(context).apply {
        isAllCaps = false; gravity = Gravity.CENTER; setPadding(0, 0, 0, 0)
        setTextColor(Color.WHITE)
        background = GradientDrawable().apply { setColor(0xff245d4c.toInt()); cornerRadius = (10 * density).roundToInt().toFloat() }
    }

    override fun updateComponent(runtime: TemplateEngine) {
        val parameters = node.typed.buttonProperties
        (view as? Button)?.apply {
            text = parameters.text
            setTextColor(parameters.color.takeIf { it.isNotEmpty() }?.let(::txColor) ?: Color.WHITE)
            setTextSize(android.util.TypedValue.COMPLEX_UNIT_PX, parameters.fontSize.toFloat() * density)
            val weight = parameters.fontWeight
            typeface = if (Build.VERSION.SDK_INT >= 28) Typeface.create(Typeface.DEFAULT, weight, false)
                       else Typeface.create("sans-serif", if (weight >= 600) Typeface.BOLD else Typeface.NORMAL)
        }
    }
}

private class CardComponent(node: RenderNode, border: BorderDrawable) : Component(node, border) {
    override fun resetReusableView() {
        (view as? NativeCardView)?.apply {
            contentView.removeAllViews()
            contentView.foreground = null
            contentView.borderDrawable = null
            setContentColor(Color.WHITE)
            configure(12.0, true)
            shadowEnabled = true
        }
    }
    override val childContainer get() = (view as? NativeCardView)?.contentView
    override fun makeView(context: Context, runtime: TemplateEngine, imageLoader: TemplateImageLoader): View = NativeCardView(context)
}

internal class CustomComponent(node: RenderNode, border: BorderDrawable) : Component(node, border) {
    var onCustomEvent: ((String, JSONObject) -> Unit)? = null

    private var previousProps = mutableMapOf<String, Any?>()
    private var components: TemplateComponentRegistry? = null

    override val childContainer: ViewGroup?
        get() = view?.let { components?.childContainer(it, node.type) } ?: (view as? ViewGroup)

    override fun makeView(context: Context, runtime: TemplateEngine, imageLoader: TemplateImageLoader): View {
        components = runtime.components
        previousProps = snapshotProps(node.props)
        return runtime.components.create(context, node) ?: error("Missing native component: ${node.type}")
    }

    override fun updateComponent(runtime: TemplateEngine) {
        val currentView = view ?: return
        components = runtime.components
        val currentProps = snapshotProps(node.props)
        val changedProps = diffProps(previousProps, currentProps)
        previousProps = currentProps
        runtime.components.update(currentView, node, changedProps) { eventName, payload ->
            onCustomEvent?.invoke(eventName, payload)
        }
    }

    override fun release() {
        view?.let { components?.destroy(it, node.type) }
        onCustomEvent = null
        previousProps.clear()
        super.release()
    }

    private fun snapshotProps(source: JSONObject): MutableMap<String, Any?> {
        val copy = mutableMapOf<String, Any?>()
        val keys = source.keys()
        while (keys.hasNext()) {
            val key = keys.next()
            copy[key] = source.opt(key)
        }
        return copy
    }

    private fun diffProps(previous: Map<String, Any?>, current: Map<String, Any?>): Set<String> {
        val changed = mutableSetOf<String>()
        for ((key, value) in current) {
            if (previous[key]?.toString() != value?.toString()) changed.add(key)
        }
        for (key in previous.keys) {
            if (key !in current) changed.add(key)
        }
        return changed
    }
}
