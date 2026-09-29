package com.templatex.android

import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.os.Build
import android.os.Looper
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.FrameLayout
import org.json.JSONArray
import org.json.JSONObject
import kotlin.math.roundToInt

/** UI-thread owner of persistent platform nodes. Receives operations, not trees. */
class NativeRenderer(private val host: FrameLayout, private val runtime: Runtime, private val imageLoader: ImageLoader,
                     private val onAction: ((String) -> Unit)? = null) : AutoCloseable {
    private class Node(val id: String, val type: String, val view: View) {
        val props = JSONObject()
        val style = JSONObject()
        var event = ""
        var parent: String? = null
        val children = mutableListOf<String>()
        var x = 0.0; var y = 0.0; var width = 0.0; var height = 0.0
    }
    private val nodes = linkedMapOf<String, Node>()
    private var root: String? = null
    private var closed = false
    private fun ui() = check(Looper.myLooper() == Looper.getMainLooper())
    private fun dp(value: Double) = (value * host.resources.displayMetrics.density).roundToInt()
    fun viewForId(id: String): View? { ui(); return nodes[id]?.view }
    fun resolvedNode(id: String): JSONObject? { ui(); return nodes[id]?.let(::resolved) }

    private fun resolved(node: Node): JSONObject = JSONObject().apply {
        put("id", node.id); put("type", node.type); put("props", JSONObject(node.props.toString()))
        for (key in node.props.keys()) put(key, node.props.get(key))
        put("text", node.props.optString("text", "")); put("disabled", node.props.optBoolean("disabled", false))
        put("fontSize", node.style.optDouble("fontSize", 15.0)); put("fontWeight", node.style.optInt("fontWeight", 400))
        put("textAlign", node.style.optString("textAlign", "left")); put("lineHeight", node.style.optDouble("lineHeight", 0.0))
        put("letterSpacing", node.style.optDouble("letterSpacing", 0.0))
        put("color", node.style.optString("color", "")); put("backgroundColor", node.style.optString("backgroundColor", ""))
        put("maxLines", node.style.optInt("maxLines", 0)); put("padding", node.style.optDouble("padding", 0.0))
        put("action", node.event); put("x", node.x); put("y", node.y); put("width", node.width); put("height", node.height)
    }

    private fun create(id: String, type: String): Node {
        check(id !in nodes)
        val context = host.context
        val view = when (type) {
            "View", "Row", "Column", "List" -> FrameLayout(context).apply { clipChildren = false; clipToPadding = false }
            "Card" -> NativeCardView(context)
            "Text" -> NativeTextView(context, runtime.textMeasurer)
            "Image" -> NativeImageView(context, imageLoader).apply { rendererOwned = true }
            "Button" -> Button(context).apply {
                isAllCaps = false; gravity = Gravity.CENTER; setPadding(0, 0, 0, 0)
                setTextColor(Color.WHITE)
                background = GradientDrawable().apply { setColor(0xff245d4c.toInt()); cornerRadius = dp(10.0).toFloat() }
            }
            else -> error("Missing native component: $type")
        }
        return Node(id, type, view)
    }

    fun apply(operations: JSONArray) {
        ui(); check(!closed)
        val changed = linkedSetOf<String>()
        // Custom factories receive initialized props, as in their existing contract.
        // Core emits create + properties before the first attach/layout operation.
        val custom = linkedMapOf<String, JSONObject>()
        fun materialize(id: String) {
            val pending = custom.remove(id) ?: return
            val nodeData = pending.getJSONObject("props")
            val type = pending.getString("type")
            val input = JSONObject().put("id", id).put("type", type).put("props", nodeData)
            val view = runtime.components.create(host.context, input) ?: error("Missing native component: $type")
            nodes[id] = Node(id, type, view).also { node ->
                for (key in nodeData.keys()) node.props.put(key, nodeData.get(key))
                val style = pending.getJSONObject("style")
                for (key in style.keys()) node.style.put(key, style.get(key))
                node.event = pending.optString("event", "")
            }
        }
        for (i in 0 until operations.length()) {
            val op = operations.getJSONObject(i)
            val id = op.optString("id")
            when (op.getString("op")) {
                "create" -> {
                    val type = op.getString("type"); check(id !in nodes && id !in custom)
                    if (runtime.components.supports(type)) custom[id] = JSONObject().put("type", type).put("props", JSONObject()).put("style", JSONObject())
                    else nodes[id] = create(id, type)
                    changed.add(id)
                }
                "property" -> {
                    val domain = op.getString("domain"); check(domain == "props" || domain == "style")
                    val values = custom[id]?.getJSONObject(domain) ?: nodes.getValue(id).let { if (domain == "props") it.props else it.style }
                    val name = op.getString("name")
                    if (op.getBoolean("remove")) values.remove(name) else values.put(name, op.get("value"))
                    changed.add(id)
                }
                "event" -> {
                    val event = op.getString("handle")
                    if (id in custom) custom.getValue(id).put("event", event) else nodes.getValue(id).event = event
                    changed.add(id)
                }
                "insert" -> {
                    val parentId = op.getString("parent"); val childId = op.getString("child")
                    materialize(parentId); materialize(childId)
                    val parent = nodes.getValue(parentId); val child = nodes.getValue(childId)
                    val group = parent.view as? ViewGroup ?: error("Parent is not a container: $parentId")
                    check(child.parent == null)
                    (child.view.parent as? ViewGroup)?.removeView(child.view)
                    val index = op.getInt("index"); parent.children.add(index, childId); child.parent = parentId
                    group.addView(child.view, index)
                }
                "remove" -> {
                    val parent = nodes.getValue(op.getString("parent")); val child = nodes.getValue(op.getString("child"))
                    check(child.parent == parent.id && parent.children.remove(child.id))
                    (parent.view as ViewGroup).removeView(child.view); child.parent = null
                }
                "delete" -> {
                    materialize(id)
                    val node = nodes.getValue(id); check(node.parent == null && node.children.isEmpty())
                    (node.view.parent as? ViewGroup)?.removeView(node.view)
                    (node.view as? NativeImageView)?.release()
                    nodes.remove(id); changed.remove(id)
                    if (root == id) root = null
                }
                "root" -> {
                    root?.let { nodes[it]?.view?.let(host::removeView) }
                    root = id.takeIf { it.isNotEmpty() }
                    root?.let { materialize(it); val node = nodes.getValue(it); check(node.parent == null); host.addView(node.view) }
                }
                "layout" -> {
                    materialize(id); val node = nodes.getValue(id)
                    node.x = op.getDouble("x"); node.y = op.getDouble("y"); node.width = op.getDouble("width"); node.height = op.getDouble("height")
                    node.view.layoutParams = FrameLayout.LayoutParams(dp(node.width), dp(node.height)).apply {
                        leftMargin = dp(node.x); topMargin = dp(node.y)
                    }
                    changed.add(id)
                }
                "size" -> host.layoutParams?.let { it.height = dp(op.getDouble("height")); host.layoutParams = it }
                else -> error("Unknown renderer operation")
            }
        }
        custom.keys.toList().forEach(::materialize)
        for (id in changed) nodes[id]?.let { node ->
            val value = resolved(node)
            val clickable = node.event.isNotEmpty() || (node.type == "Button" && onAction != null)
            node.view.setOnClickListener(if (clickable) View.OnClickListener { clicked ->
                nodes[id]?.takeIf { !closed && it.view === clicked && clicked.isEnabled && clicked.isClickable }?.let { current ->
                    runCatching { if (onAction != null) onAction.invoke(current.id) else runtime.dispatch(current.event) }
                        .onFailure { runtime.onError?.invoke(it.toString()) }
                }
            } else null)
            node.view.isClickable = clickable && !value.getBoolean("disabled")
            if (runtime.components.supports(node.type)) {
                runtime.components.update(node.view, value)
                return@let
            }
            when (val view = node.view) {
                is NativeTextView -> view.configure(value)
                is NativeImageView -> {
                    view.onLoad = { url, width, height ->
                        nodes[id]?.takeIf { !closed && it.view === view }?.let { current ->
                            current.props.optString("loadAction").takeIf(String::isNotEmpty)?.let { handle ->
                                runCatching { runtime.dispatch(handle, JSONObject().put("url", url).put("width", width).put("height", height).toString()) }
                                    .onFailure { runtime.onError?.invoke(it.toString()) }
                            }
                        }
                    }
                    view.onError = { url ->
                        nodes[id]?.takeIf { !closed && it.view === view }?.let { current ->
                            current.props.optString("errorAction").takeIf(String::isNotEmpty)?.let { handle ->
                                runCatching { runtime.dispatch(handle, JSONObject().put("url", url).toString()) }
                                    .onFailure { runtime.onError?.invoke(it.toString()) }
                            }
                        }
                    }
                    view.configure(value)
                }
                is Button -> {
                    view.text = value.getString("text"); view.textSize = value.getDouble("fontSize").toFloat()
                    val weight = value.getInt("fontWeight")
                    view.typeface = if (Build.VERSION.SDK_INT >= 28) Typeface.create(Typeface.DEFAULT, weight, false)
                                    else Typeface.create("sans-serif", if (weight >= 600) Typeface.BOLD else Typeface.NORMAL)
                    view.isEnabled = !value.getBoolean("disabled") && (onAction != null || node.event.isNotEmpty())
                }
                else -> Unit
            }
            if (node.type == "View" || node.type == "Row" || node.type == "Column" || node.type == "Text") {
                val background = value.optString("backgroundColor", "")
                node.view.setBackgroundColor(if (background.isEmpty()) Color.TRANSPARENT else Color.parseColor(background))
            }
        }
    }

    override fun close() {
        ui(); if (closed) return
        closed = true
        nodes.values.forEach { (it.view as? NativeImageView)?.release() }
        host.removeAllViews(); nodes.clear(); root = null
    }
}
