package com.templatex.android

import android.content.Context
import android.view.View
import android.view.ViewGroup
import android.widget.FrameLayout
import android.widget.HorizontalScrollView
import android.widget.ScrollView

internal class ScrollComponent(node: RenderNode, border: BorderDrawable) : Component(node, border) {
    private var horizontal: Boolean? = null
    private var scroller: FrameLayout? = null
    private var content: FrameLayout? = null
    override val childContainer: ViewGroup? get() = content

    override fun makeView(context: Context, runtime: TemplateEngine, imageLoader: TemplateImageLoader): View =
        ClipFrameLayout(context).also { rebuild(it, node.typed.scrollProperties.orientation == Orientation.HORIZONTAL) }

    private fun rebuild(host: FrameLayout, direction: Boolean) {
        val oldContent = content
        val oldScroller = scroller
        val x = oldScroller?.scrollX ?: 0
        val y = oldScroller?.scrollY ?: 0
        oldContent?.let { (it.parent as? ViewGroup)?.removeView(it) }
        host.removeAllViews()
        val next = if (direction) HorizontalScrollView(host.context) else ScrollView(host.context)
        next.isHorizontalScrollBarEnabled = direction
        next.isVerticalScrollBarEnabled = !direction
        next.clipToPadding = true
        val body = oldContent ?: FrameLayout(host.context).apply { clipChildren = false; clipToPadding = false }
        next.addView(body, FrameLayout.LayoutParams(0, 0))
        host.addView(next, FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))
        content = body
        scroller = next
        horizontal = direction
        next.post { if (scroller === next) next.scrollTo(if (direction) x else 0, if (direction) 0 else y) }
    }

    override fun updateComponent(runtime: TemplateEngine) {
        val host = view as? FrameLayout ?: return
        val direction = node.typed.scrollProperties.orientation == Orientation.HORIZONTAL
        if (horizontal != direction) rebuild(host, direction)
        val enabled = node.typed.scrollProperties.scrollBarEnable
        scroller?.isHorizontalScrollBarEnabled = enabled && direction
        scroller?.isVerticalScrollBarEnabled = enabled && !direction
        val bounds = childBounds?.invoke().orEmpty()
        val padding = (node.typed.padding * host.resources.displayMetrics.density).toInt()
        val widths = border.widths()
        content?.layoutParams = FrameLayout.LayoutParams(
            if (direction) (bounds.maxOfOrNull { it.right } ?: 0) + padding + widths[1].toInt() else ViewGroup.LayoutParams.MATCH_PARENT,
            if (direction) ViewGroup.LayoutParams.MATCH_PARENT else (bounds.maxOfOrNull { it.bottom } ?: 0) + padding + widths[2].toInt())
    }

    override fun release() {
        scroller = null
        content = null
        childBounds = null
        super.release()
    }
}
