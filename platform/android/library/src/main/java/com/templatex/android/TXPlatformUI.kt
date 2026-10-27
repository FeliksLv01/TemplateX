package com.templatex.android

import android.content.Context
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.os.Build
import android.view.Gravity
import android.view.View
import android.widget.Button
import org.json.JSONObject
import kotlin.math.roundToInt

internal open class TXPlatformUI(val node: TXRenderNode, val border: TXBorderDrawable) {
    var view: View? = null
    var mountView: TXShadowFrameLayout? = null

    open fun makeView(context: Context, runtime: TXTemplateEngine, imageLoader: ImageLoader): View =
        TXClipFrameLayout(context).apply { clipChildren = false; clipToPadding = false }

    open val childContainer: android.view.ViewGroup? get() = view as? android.view.ViewGroup
    var childBounds: (() -> List<android.graphics.Rect>)? = null

    open fun updateComponent(runtime: TXTemplateEngine) {}

    fun update(runtime: TXTemplateEngine, styler: TXViewStyler, interaction: TXNodeInteraction, onAction: ((String) -> Unit)?) {
        val view = view ?: return
        updateEvent(interaction, onAction)
        styler.apply(this, view)
        updateComponent(runtime)
    }

    open fun updateEvent(interaction: TXNodeInteraction, onAction: ((String) -> Unit)?) {
        val view = view ?: return
        interaction.update(node, view)
        if (view is Button) view.isEnabled = !node.typed.buttonProperties.disabled && (onAction != null || node.event.isNotEmpty())
    }

    open fun release() {
        mountView?.let { mount ->
            (mount.parent as? android.view.ViewGroup)?.removeView(mount)
            view?.let(mount::removeView)
        }
    }

    companion object {
        fun create(node: TXRenderNode, density: Float): TXPlatformUI {
            val border = TXBorderDrawable(density)
            return when (node.type) {
                "Text" -> TXTextUI(node, border)
                "Image" -> TXImageUI(node, border)
                "CheckBox" -> TXCheckBoxUI(node, border, density)
                "TextField" -> TXTextFieldUI(node, border, density)
                "Button" -> TXButtonUI(node, border, density)
                "Card" -> TXCardUI(node, border)
                "List" -> TXListUI(node, border, density)
                "Scroll" -> TXScrollUI(node, border)
                "View", "Row", "Column" -> TXPlatformUI(node, border)
                else -> TXCustomUI(node, border)
            }
        }
    }
}

private class TXTextUI(node: TXRenderNode, border: TXBorderDrawable) : TXPlatformUI(node, border) {
    override fun makeView(context: Context, runtime: TXTemplateEngine, imageLoader: ImageLoader): View =
        NativeTextView(context, runtime.textMeasurer)

    override fun updateComponent(runtime: TXTemplateEngine) {
        (view as? NativeTextView)?.configure(node.typed.textProperties, node.width.toFloat(), border.widths())
    }
}

internal class TXImageUI(node: TXRenderNode, border: TXBorderDrawable) : TXPlatformUI(node, border) {
    var onLoad: ((String, Int, Int) -> Unit)? = null
    var onError: ((String) -> Unit)? = null

    override fun makeView(context: Context, runtime: TXTemplateEngine, imageLoader: ImageLoader): View =
        NativeImageView(context, imageLoader).apply { rendererOwned = true }

    override fun updateComponent(runtime: TXTemplateEngine) {
        (view as? NativeImageView)?.apply {
            onLoad = { url, width, height -> this@TXImageUI.onLoad?.invoke(url, width, height) }
            onError = { url -> this@TXImageUI.onError?.invoke(url) }
            configure(node.typed.imageProperties)
        }
    }

    override fun release() {
        (view as? NativeImageView)?.release()
        super.release()
    }
}

private class TXButtonUI(node: TXRenderNode, border: TXBorderDrawable, private val density: Float) : TXPlatformUI(node, border) {
    override fun makeView(context: Context, runtime: TXTemplateEngine, imageLoader: ImageLoader): View = Button(context).apply {
        isAllCaps = false; gravity = Gravity.CENTER; setPadding(0, 0, 0, 0)
        setTextColor(Color.WHITE)
        background = GradientDrawable().apply { setColor(0xff245d4c.toInt()); cornerRadius = (10 * density).roundToInt().toFloat() }
    }

    override fun updateComponent(runtime: TXTemplateEngine) {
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

private class TXCardUI(node: TXRenderNode, border: TXBorderDrawable) : TXPlatformUI(node, border) {
    override val childContainer get() = (view as? NativeCardView)?.contentView
    override fun makeView(context: Context, runtime: TXTemplateEngine, imageLoader: ImageLoader): View = NativeCardView(context)
}

private class TXCustomUI(node: TXRenderNode, border: TXBorderDrawable) : TXPlatformUI(node, border) {
    override fun makeView(context: Context, runtime: TXTemplateEngine, imageLoader: ImageLoader): View =
        runtime.components.create(context, node) ?: error("Missing native component: ${node.type}")

    override fun updateComponent(runtime: TXTemplateEngine) {
        view?.let { runtime.components.update(it, node) }
    }
}
