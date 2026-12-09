package com.templatex.android

import android.view.View

internal class NodeInteraction(private val runtime: TemplateEngine, private val onAction: ((String) -> Unit)?,
    private val nodeFor: (String) -> RenderNode?, private val viewFor: (String) -> View?,
    private val active: () -> Boolean) {

    private val longPressViews = java.util.WeakHashMap<View, String>()

    fun detach(view: View) {
        if (longPressViews.remove(view) != null) {
            view.setOnLongClickListener(null)
            view.isLongClickable = false
        }
    }

    fun update(node: RenderNode, view: View) {
        if (node.componentType == ComponentType.CHECK_BOX) return
        if (node.longPressEvent.isNotEmpty()) {
            if (longPressViews[view] != node.id) {
                val id = node.id
                view.setOnLongClickListener { clicked ->
                    val current = nodeFor(id)
                    if (!active() || current == null || viewFor(id) !== clicked || !clicked.isEnabled ||
                        current.longPressEvent.isEmpty()) false
                    else {
                        runtime.dispatch(current.longPressEvent)
                        true
                    }
                }
                longPressViews[view] = id
            }
        } else detach(view)
        val clickable = node.event.isNotEmpty() || (node.componentType == ComponentType.BUTTON && onAction != null)
        view.setOnClickListener(if (clickable) View.OnClickListener { clicked ->
            val current = nodeFor(node.id)
            if (active() && current != null && viewFor(node.id) === clicked && clicked.isEnabled && clicked.isClickable) {
                runCatching { if (onAction != null) onAction.invoke(current.id) else runtime.dispatch(current.event) }
                    .onFailure { runtime.onError?.invoke(it.toString()) }
            }
        } else null)
        view.isClickable = clickable && !node.typed.disabled
    }
}
