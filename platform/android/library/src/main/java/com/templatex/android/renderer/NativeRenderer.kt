package com.templatex.android

import android.os.Looper
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.FrameLayout
import org.json.JSONArray
import org.json.JSONObject
import kotlin.math.roundToInt

class NativeRenderer(private val host: FrameLayout, private val runtime: TemplateEngine, private val imageLoader: TemplateImageLoader,
                     private val onAction: ((String) -> Unit)? = null) : AutoCloseable {
    init { host.clipChildren = false; host.clipToPadding = false }
    private val uis = linkedMapOf<String, Component>()
    var renderedSize = android.util.SizeF(0f, 0f)
        private set
    private var root: String? = null
    private var closed = false
    private val density = host.resources.displayMetrics.density
    private val styler = ViewStyler(density)
    private val interaction = NodeInteraction(runtime, onAction, { uis[it]?.node }, { uis[it]?.view }, { !closed })
    private fun ui() = check(Looper.myLooper() == Looper.getMainLooper())
    private fun dp(value: Double) = (value * density).roundToInt()
    fun viewForId(id: String): View? {
        ui()
        val target = uis[id] ?: return null
        return target.view?.also { target.exposedToHost = true }
    }
    fun resolvedNode(id: String): JSONObject? { ui(); return uis[id]?.node?.debugSnapshot() }

    private fun platformUI(id: String) = uis.getValue(id)

    private fun setWindowActive(id: String, active: Boolean) {
        val ui = uis[id] ?: return
        if (ui is ListComponent && ui.isVirtual) ui.setWindowActive(active, runtime)
        else if (ui is TabsComponent) ui.windowActive = active
        else ui.node.children.forEach { setWindowActive(it, active) }
    }

    private fun materialize(ui: Component): View {
        ui.view?.let { return it }
        val view = pool[ui.node.type]?.pollLast() ?: ui.makeView(host.context, runtime, imageLoader)
        if (view is NativeCardView) view.contentView.foreground = ui.border else view.foreground = ui.border
        ui.view = view
        ui.childBounds = { ui.node.children.mapNotNull { id -> uis[id]?.node?.let { node ->
            android.graphics.Rect(dp(node.x), dp(node.y), dp(node.x + node.width), dp(node.y + node.height))
        } } }
        ui.mountView = ShadowFrameLayout(host.context).apply { setContent(view) }
        if (ui is ListComponent) {
            ui.cellView = { id -> uis[id]?.let { materializeSubtree(id) } }
            ui.cellHeight = { id -> uis[id]?.node?.height ?: 0.0 }
            ui.cellWidth = { id -> uis[id]?.node?.width ?: 0.0 }
            ui.requestWindow = { id, first, count ->
                if (!closed && !runtime.isClosed) runtime.setListWindow(id, first, count)
            }
        }
        if (ui is TabsComponent) ui.setPageWindowActive = ::setWindowActive
        if (ui is ControlComponent) {
            ui.onControlEvent = { handle, payload ->
                if (!closed && !runtime.isClosed && uis[ui.node.id] === ui && handle.isNotEmpty()) runCatching {
                    runtime.dispatch(handle, payload.toString())
                }.onFailure { runtime.onError?.invoke(it.toString()) }
            }
        }
        if (ui is CheckBoxComponent) {
            val id = ui.node.id
            ui.onChange = { checked ->
                val handle = ui.node.typed.checkBoxProperties.changeAction
                if (!closed && !runtime.isClosed && uis[id] === ui && handle.isNotEmpty()) runCatching {
                    runtime.dispatch(handle, JSONObject().put("checked", checked).put("indeterminate", false).toString())
                }.onFailure { runtime.onError?.invoke(it.toString()) }
            }
        }
        if (ui is TextFieldComponent) {
            val id = ui.node.id
            ui.onInput = { payload ->
                val handle = ui.node.typed.textFieldProperties.inputAction
                if (!closed && !runtime.isClosed && uis[id] === ui && handle.isNotEmpty()) runCatching {
                    runtime.dispatch(handle, payload.toString())
                }.onFailure { runtime.onError?.invoke(it.toString()) }
            }
        }
        if (ui is CustomComponent) {
            val id = ui.node.id
            ui.onCustomEvent = { eventName, payload ->
                if (!closed && !runtime.isClosed && uis[id] === ui && eventName.isNotEmpty()) {
                    runCatching {
                        runtime.dispatch("custom:$id:$eventName", payload.toString())
                    }.onFailure { runtime.onError?.invoke(it.toString()) }
                }
            }
        }
        if (ui is ImageComponent) {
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

    private fun isDeferred(node: RenderNode): Boolean {
        var ancestor = node.parent
        while (ancestor != null) {
            val parent = uis[ancestor] ?: break
            if (parent is ListComponent && parent.isVirtual) return true
            ancestor = parent.node.parent
        }
        return false
    }

    private fun materializeSubtree(id: String): View {
        val target = platformUI(id)
        val view = materialize(target)
        val group = target.childContainer
        if ((target as? ListComponent)?.isVirtual != true) target.node.children.forEachIndexed { index, childID ->
            materializeSubtree(childID)
            val mount = platformUI(childID).mountView ?: error("Missing child mount: $childID")
            if (target is TabsComponent) {
                target.insertPage(index, mount)
                return@forEachIndexed
            }
            if (group == null) error("Cell parent is not a container: $id")
            if (mount.parent !== group) {
                (mount.parent as? ViewGroup)?.removeView(mount)
                group.addView(mount, index)
            }
        }
        val node = target.node
        target.mountView?.layoutParams = FrameLayout.LayoutParams(dp(node.width), dp(node.height)).apply {
            if (node.parent?.let { uis[it] as? ListComponent }?.isVirtual != true && node.parent?.let { uis[it] } !is TabsComponent) {
                leftMargin = dp(node.x); topMargin = dp(node.y)
            }
        }
        target.update(runtime, styler, interaction, onAction)
        return target.mountView ?: view
    }

    private val changed = linkedSetOf<String>()
    private val contentChanged = linkedSetOf<String>()
    private val appearanceChanged = linkedSetOf<String>()
    private val eventChanged = linkedSetOf<String>()
    private val partial = linkedSetOf<String>()

    private val consumer = object : MutationConsumer {
        override fun create(id: String, type: String) {
            check(id !in uis)
            uis[id] = Component.create(RenderNode(id, type), density)
            changed.add(id)
        }
        override fun property(id: String, domain: RenderDomain, name: String, value: Any?) {
            val node = platformUI(id).node
            val remove = value == null
            val update = node.applyProperty(domain, name, remove, value)
            if (domain == RenderDomain.PROPS && name == InternalProperty.LONG_PRESS_ACTION &&
                (!runtime.components.supports(node.type) || GeneratedCatalogManifest.value(node.type) != null)) {
                node.longPressEvent = value as? String ?: ""
                eventChanged.add(id)
            } else if (runtime.components.supports(node.type)) {
                contentChanged.add(id); appearanceChanged.add(id)
            } else if (update == GeneratedUpdate.COMPONENT) {
                contentChanged.add(id)
            } else if (update == GeneratedUpdate.APPEARANCE) {
                appearanceChanged.add(id)
            } else if (update == GeneratedUpdate.COMPONENT_AND_APPEARANCE) {
                contentChanged.add(id); appearanceChanged.add(id)
            } else if (update == GeneratedUpdate.INTERACTION) {
                eventChanged.add(id)
            } else if (update == GeneratedUpdate.NONE) {
                Unit
            } else changed.add(id)
        }
        override fun event(id: String, handle: String) {
            val target = platformUI(id)
            target.node.event = handle
            target.updateEvent(interaction, onAction)
        }
        override fun insert(parentID: String, childID: String, index: Int) {
            val parentUI = platformUI(parentID); val childUI = platformUI(childID)
            val parent = parentUI.node; val child = childUI.node
            check(child.parent == null)
            parent.children.add(index, childID); child.parent = parentID
            if ((parentUI as? ListComponent)?.isVirtual == true) contentChanged.add(parentID)
            if ((parentUI as? ListComponent)?.isVirtual != true && (parentUI.view != null || !isDeferred(parent))) {
                materialize(parentUI); materialize(childUI)
                if (parentUI is TabsComponent) {
                    parentUI.insertPage(index, childUI.mountView!!)
                    contentChanged.add(parentID)
                    return
                }
                val group = parentUI.childContainer
                    ?: error("Parent is not a container: $parentID")
                (childUI.mountView?.parent as? ViewGroup)?.removeView(childUI.mountView)
                group.addView(childUI.mountView, index)
            }
        }
        override fun remove(parentID: String, childID: String) {
            val parent = platformUI(parentID).node
            val childUI = platformUI(childID); val child = childUI.node
            check(child.parent == parent.id && parent.children.remove(child.id))
            (platformUI(parentID) as? TabsComponent)?.let { tabs ->
                childUI.mountView?.let(tabs::removePage)
                contentChanged.add(parentID)
            }
            childUI.mountView?.let { (it.parent as? ViewGroup)?.removeView(it) }
            child.parent = null
            if ((uis[parent.id] as? ListComponent)?.isVirtual == true) contentChanged.add(parent.id)
        }
        override fun delete(id: String) {
            val ui = platformUI(id); val node = ui.node
            check(node.parent == null && node.children.isEmpty())
            recycle(ui); uis.remove(id); changed.remove(id)
            if (root == id) root = null
        }
        override fun root(id: String) {
            root?.let { uis[it]?.mountView?.let(host::removeView) }
            root = id.takeIf { it.isNotEmpty() }
            root?.let { val ui = platformUI(it); check(ui.node.parent == null); materialize(ui); host.addView(ui.mountView) }
        }
        override fun layout(id: String, x: Double, y: Double, width: Double, height: Double) {
            val ui = platformUI(id); val node = ui.node
            val previousWidth = node.width; val previousHeight = node.height
            node.x = x; node.y = y
            node.width = width; node.height = height
            if (node.parent?.let { uis[it] } is ScrollComponent) node.parent?.let(contentChanged::add)
            if (ui.view != null || !isDeferred(node)) {
                materialize(ui)
                ui.mountView?.layoutParams = FrameLayout.LayoutParams(dp(node.width), dp(node.height)).apply {
                    if (node.parent?.let { uis[it] as? ListComponent }?.isVirtual != true && node.parent?.let { uis[it] } !is TabsComponent) {
                        leftMargin = dp(node.x); topMargin = dp(node.y)
                    }
                }
            }
            if (previousWidth != node.width || previousHeight != node.height || runtime.components.supports(node.type))
                changed.add(id)
            if ((node.parent?.let { uis[it] } as? ListComponent)?.isVirtual == true &&
                (previousWidth != node.width || previousHeight != node.height)) node.parent?.let(contentChanged::add)
        }
        override fun size(width: Double, height: Double) {
            renderedSize = android.util.SizeF(width.toFloat(), height.toFloat())
            host.layoutParams?.let { it.height = dp(height); host.layoutParams = it }
        }
    }

    fun apply(operations: JSONArray) = applyBatch { operations.visit(consumer) }

    fun apply(buffer: java.nio.ByteBuffer) = applyBatch { RenderParcel(buffer).visit(consumer) }

    private var applying = false

    private inline fun applyBatch(read: () -> Unit) {
        ui(); check(!closed && !applying)
        applying = true
        try {
            read()
            flush()
        } finally {
            applying = false
            changed.clear(); contentChanged.clear(); appearanceChanged.clear(); eventChanged.clear(); partial.clear()
        }
    }

    private fun flush() {
        for (id in changed) {
            val ui = uis[id] ?: continue
            if (ui.view == null && isDeferred(ui.node)) continue
            materialize(ui)
            ui.update(runtime, styler, interaction, onAction)
        }
        partial.addAll(contentChanged); partial.addAll(appearanceChanged); partial.addAll(eventChanged)
        partial.removeAll(changed)
        for (id in partial) {
            val target = uis[id] ?: continue
            val view = materialize(target)
            if (eventChanged.contains(id)) target.updateEvent(interaction, onAction)
            if (appearanceChanged.contains(id)) styler.apply(target, view)
            if (contentChanged.contains(id)) target.updateComponent(runtime)
        }
    }

    private val pool = mutableMapOf<String, java.util.ArrayDeque<View>>()

    private fun recycle(ui: Component) {
        val view = ui.view
        if (view != null) interaction.detach(view)
        ui.release()
        if (view == null || ui.node.componentType !in pooledTypes) return
        view.contentDescription = null
        view.importantForAccessibility = View.IMPORTANT_FOR_ACCESSIBILITY_AUTO
        view.isPressed = false
        view.isSelected = false
        view.isActivated = false
        view.clearFocus()
        view.alpha = 1f
        view.visibility = View.VISIBLE
        view.background = null
        view.foreground = null
        view.setPadding(0, 0, 0, 0)
        ui.resetReusableView()
        if (ui.exposedToHost) return
        val bucket = pool.getOrPut(ui.node.type) { java.util.ArrayDeque() }
        if (bucket.size < 32) bucket.addLast(view)
    }

    private companion object {
        val pooledTypes = setOf(ComponentType.VIEW, ComponentType.ROW, ComponentType.COLUMN, ComponentType.TEXT, ComponentType.IMAGE, ComponentType.CARD)
    }

    override fun close() {
        ui(); if (closed) return
        closed = true
        uis.values.forEach { ui -> ui.view?.let(interaction::detach); ui.release() }
        pool.clear(); host.removeAllViews(); uis.clear(); root = null
        renderedSize = android.util.SizeF(0f, 0f)
        host.layoutParams?.let { it.height = 0; host.layoutParams = it }
    }
}
