package com.templatex.android

import android.os.Looper
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.FrameLayout
import org.json.JSONArray
import org.json.JSONObject
import kotlin.math.roundToInt

class TXNativeRenderer(private val host: FrameLayout, private val runtime: TXTemplateEngine, private val imageLoader: TXImageLoader,
                     private val onAction: ((String) -> Unit)? = null) : AutoCloseable {
    init { host.clipChildren = false; host.clipToPadding = false }
    private val uis = linkedMapOf<String, TXPlatformUI>()
    var renderedSize = android.util.SizeF(0f, 0f)
        private set
    private var root: String? = null
    private var closed = false
    private val density = host.resources.displayMetrics.density
    private val styler = TXViewStyler(density)
    private val interaction = TXNodeInteraction(runtime, onAction, { uis[it]?.node }, { uis[it]?.view }, { !closed })
    private fun ui() = check(Looper.myLooper() == Looper.getMainLooper())
    private fun dp(value: Double) = (value * density).roundToInt()
    fun viewForId(id: String): View? { ui(); return uis[id]?.view }
    fun resolvedNode(id: String): JSONObject? { ui(); return uis[id]?.node?.debugSnapshot() }

    private fun platformUI(id: String) = uis.getValue(id)

    private fun materialize(ui: TXPlatformUI): View {
        ui.view?.let { return it }
        val view = ui.makeView(host.context, runtime, imageLoader)
        if (view is TXNativeCardView) view.contentView.foreground = ui.border else view.foreground = ui.border
        ui.view = view
        ui.childBounds = { ui.node.children.mapNotNull { id -> uis[id]?.node?.let { node ->
            android.graphics.Rect(dp(node.x), dp(node.y), dp(node.x + node.width), dp(node.y + node.height))
        } } }
        ui.mountView = TXShadowFrameLayout(host.context).apply { setContent(view) }
        if (ui is TXListUI) {
            ui.cellView = { id -> uis[id]?.let { materializeSubtree(id) } }
            ui.cellHeight = { id -> uis[id]?.node?.height ?: 0.0 }
            ui.cellWidth = { id -> uis[id]?.node?.width ?: 0.0 }
            ui.requestWindow = { id, first, count ->
                if (!closed && !runtime.isClosed) runtime.setListWindow(id, first, count)
            }
        }
        if (ui is TXCheckBoxUI) {
            val id = ui.node.id
            ui.onChange = { checked ->
                val handle = ui.node.typed.checkBoxProperties.changeAction
                if (!closed && !runtime.isClosed && uis[id] === ui && handle.isNotEmpty()) runCatching {
                    runtime.dispatch(handle, JSONObject().put("checked", checked).put("indeterminate", false).toString())
                }.onFailure { runtime.onError?.invoke(it.toString()) }
            }
        }
        if (ui is TXTextFieldUI) {
            val id = ui.node.id
            ui.onInput = { payload ->
                val handle = ui.node.typed.textFieldProperties.inputAction
                if (!closed && !runtime.isClosed && uis[id] === ui && handle.isNotEmpty()) runCatching {
                    runtime.dispatch(handle, payload.toString())
                }.onFailure { runtime.onError?.invoke(it.toString()) }
            }
        }
        if (ui is TXImageUI) {
            val id = ui.node.id
            ui.onLoad = { url, width, height ->
                if (!closed && uis[id] === ui) {
                    val handle = ui.node.typed.imageProperties.loadAction
                    if (handle.isNotEmpty()) runCatching {
                        runtime.dispatch(handle, JSONObject().put("url", url).put("width", width).put("height", height).toString())
                    }.onFailure { runtime.onError?.invoke(it.toString()) }
                }
            }
            ui.onError = { url ->
                if (!closed && uis[id] === ui) {
                    val handle = ui.node.typed.imageProperties.errorAction
                    if (handle.isNotEmpty()) runCatching {
                        runtime.dispatch(handle, JSONObject().put("url", url).toString())
                    }.onFailure { runtime.onError?.invoke(it.toString()) }
                }
            }
        }
        return view
    }

    private fun isDeferred(node: TXRenderNode): Boolean {
        var ancestor = node.parent
        while (ancestor != null) {
            val parent = uis[ancestor] ?: break
            if (parent is TXListUI && parent.isVirtual) return true
            ancestor = parent.node.parent
        }
        return false
    }

    private fun materializeSubtree(id: String): View {
        val target = platformUI(id)
        val view = materialize(target)
        val group = target.childContainer
        target.node.children.forEachIndexed { index, childID ->
            val child = materializeSubtree(childID)
            val mount = platformUI(childID).mountView ?: error("Missing child mount: $childID")
            if (group == null) error("Cell parent is not a container: $id")
            if (mount.parent !== group) {
                (mount.parent as? ViewGroup)?.removeView(mount)
                group.addView(mount, index)
            }
        }
        val node = target.node
        target.mountView?.layoutParams = FrameLayout.LayoutParams(dp(node.width), dp(node.height)).apply {
            if (node.parent?.let { uis[it] as? TXListUI }?.isVirtual != true) {
                leftMargin = dp(node.x); topMargin = dp(node.y)
            }
        }
        target.update(runtime, styler, interaction, onAction)
        return target.mountView ?: view
    }

    fun apply(operations: JSONArray) {
        ui(); check(!closed)
        val changed = linkedSetOf<String>()
        val contentChanged = linkedSetOf<String>()
        val appearanceChanged = linkedSetOf<String>()
        val eventChanged = linkedSetOf<String>()
        for (i in 0 until operations.length()) {
            val op = operations.getJSONObject(i)
            val id = op.optString("id")
            when (op.getString("op")) {
                "create" -> {
                    val type = op.getString("type"); check(id !in uis)
                    uis[id] = TXPlatformUI.create(TXRenderNode(id, type), density)
                    changed.add(id)
                }
                "property" -> {
                    val node = platformUI(id).node
                    val remove = op.getBoolean("remove")
                    val domain = op.getString("domain"); val name = op.getString("name")
                    val update = node.applyProperty(domain, name, remove,
                        if (remove) null else op.get("value"))
                    if (runtime.components.supports(node.type)) {
                        contentChanged.add(id); appearanceChanged.add(id)
                    } else if (update == TXGeneratedUpdate.COMPONENT) {
                        contentChanged.add(id)
                    } else if (update == TXGeneratedUpdate.APPEARANCE) {
                        appearanceChanged.add(id)
                    } else if (update == TXGeneratedUpdate.COMPONENT_AND_APPEARANCE) {
                        contentChanged.add(id); appearanceChanged.add(id)
                    } else if (update == TXGeneratedUpdate.INTERACTION) {
                        eventChanged.add(id)
                    } else if (update == TXGeneratedUpdate.NONE) {
                        Unit
                    } else changed.add(id)
                }
                "event" -> {
                    val target = platformUI(id)
                    target.node.event = op.getString("handle")
                    target.updateEvent(interaction, onAction)
                }
                "insert" -> {
                    val parentID = op.getString("parent"); val childID = op.getString("child")
                    val parentUI = platformUI(parentID); val childUI = platformUI(childID)
                    val parent = parentUI.node; val child = childUI.node
                    check(child.parent == null)
                    val index = op.getInt("index"); parent.children.add(index, childID); child.parent = parentID
                    if ((parentUI as? TXListUI)?.isVirtual == true) contentChanged.add(parentID)
                    if ((parentUI as? TXListUI)?.isVirtual != true && (parentUI.view != null || !isDeferred(parent))) {
                        val parentView = materialize(parentUI); materialize(childUI)
                        val group = parentUI.childContainer
                            ?: error("Parent is not a container: $parentID")
                        (childUI.mountView?.parent as? ViewGroup)?.removeView(childUI.mountView)
                        group.addView(childUI.mountView, index)
                    }
                }
                "remove" -> {
                    val parent = platformUI(op.getString("parent")).node
                    val childUI = platformUI(op.getString("child")); val child = childUI.node
                    check(child.parent == parent.id && parent.children.remove(child.id))
                    childUI.mountView?.let { (it.parent as? ViewGroup)?.removeView(it) }
                    child.parent = null
                    if ((uis[parent.id] as? TXListUI)?.isVirtual == true) contentChanged.add(parent.id)
                }
                "delete" -> {
                    val ui = platformUI(id); val node = ui.node
                    check(node.parent == null && node.children.isEmpty())
                    ui.release(); uis.remove(id); changed.remove(id)
                    if (root == id) root = null
                }
                "root" -> {
                    root?.let { uis[it]?.mountView?.let(host::removeView) }
                    root = id.takeIf { it.isNotEmpty() }
                    root?.let { val ui = platformUI(it); check(ui.node.parent == null); materialize(ui); host.addView(ui.mountView) }
                }
                "layout" -> {
                    val ui = platformUI(id); val node = ui.node
                    val previousWidth = node.width; val previousHeight = node.height
                    node.x = op.getDouble("x"); node.y = op.getDouble("y")
                    node.width = op.getDouble("width"); node.height = op.getDouble("height")
                    if (node.parent?.let { uis[it] } is TXScrollUI) node.parent?.let(contentChanged::add)
                    if (ui.view != null || !isDeferred(node)) {
                        materialize(ui)
                        ui.mountView?.layoutParams = FrameLayout.LayoutParams(dp(node.width), dp(node.height)).apply {
                            if (node.parent?.let { uis[it] as? TXListUI }?.isVirtual != true) {
                                leftMargin = dp(node.x); topMargin = dp(node.y)
                            }
                        }
                    }
                    if (previousWidth != node.width || previousHeight != node.height || runtime.components.supports(node.type))
                        changed.add(id)
                    if ((node.parent?.let { uis[it] } as? TXListUI)?.isVirtual == true &&
                        (previousWidth != node.width || previousHeight != node.height)) node.parent?.let(contentChanged::add)
                }
                "size" -> {
                    renderedSize = android.util.SizeF(op.getDouble("width").toFloat(), op.getDouble("height").toFloat())
                    host.layoutParams?.let { it.height = dp(op.getDouble("height")); host.layoutParams = it }
                }
                else -> error("Unknown renderer operation")
            }
        }
        for (id in changed) {
            val ui = uis[id] ?: continue
            if (ui.view == null && isDeferred(ui.node)) continue
            materialize(ui)
            ui.update(runtime, styler, interaction, onAction)
        }
        for (id in (contentChanged + appearanceChanged + eventChanged) - changed) {
            val target = uis[id] ?: continue
            val view = materialize(target)
            if (eventChanged.contains(id)) target.updateEvent(interaction, onAction)
            if (appearanceChanged.contains(id)) styler.apply(target, view)
            if (contentChanged.contains(id)) target.updateComponent(runtime)
        }
    }

    override fun close() {
        ui(); if (closed) return
        closed = true
        uis.values.forEach { it.release() }
        host.removeAllViews(); uis.clear(); root = null
        renderedSize = android.util.SizeF(0f, 0f)
        host.layoutParams?.let { it.height = 0; host.layoutParams = it }
    }
}
