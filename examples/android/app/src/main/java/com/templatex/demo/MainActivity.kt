package com.templatex.demo

import android.app.Activity
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.BitmapFactory
import android.graphics.drawable.BitmapDrawable
import android.graphics.drawable.GradientDrawable
import android.os.Bundle
import android.view.Gravity
import android.view.View
import android.widget.Button
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import org.json.JSONObject
import kotlin.math.roundToInt
import com.templatex.android.Runtime
import com.templatex.android.NativeTextView
import com.templatex.android.ImageLoader
import com.templatex.android.ImageLoadTask
import com.templatex.android.NativeImageView
import com.templatex.android.NativeCardView
import android.os.Handler
import android.os.Looper
import java.net.URL
import java.util.concurrent.Executors

private class DemoImageLoader(private val activity: Activity) : ImageLoader {
    private val worker = Executors.newCachedThreadPool()
    private val main = Handler(Looper.getMainLooper())

    override fun load(url: String, completion: (android.graphics.drawable.Drawable?) -> Unit): ImageLoadTask? {
        if (!url.startsWith("https://")) return null
        val request = worker.submit {
            val bitmap = runCatching {
                URL(url).openConnection().apply { connectTimeout = 5000; readTimeout = 5000 }
                    .getInputStream().use(BitmapFactory::decodeStream)
            }.getOrNull()
            main.post { completion(bitmap?.let { BitmapDrawable(activity.resources, it) }) }
        }
        return ImageLoadTask { request.cancel(true) }
    }

    fun close() { worker.shutdownNow() }
}

class MainActivity : Activity() {
    private var engine: Runtime? = null
    private var template: ByteArray? = null
    private val views = mutableMapOf<String, View>()
    private val resolvedNodes = mutableMapOf<String, JSONObject>()
    private val imageLoader by lazy { DemoImageLoader(this) }
    private val card by lazy { FrameLayout(this).apply { background = background(Color.WHITE, 20) } }
    private val status by lazy {
        TextView(this).apply {
            textSize = 12f
            setTextColor(0xff657970.toInt())
            gravity = Gravity.CENTER
            setPadding(0, dp(20), 0, dp(20))
        }
    }
    private val expressions by lazy {
        TextView(this).apply {
            textSize = 13f
            setTextColor(0xff173b36.toInt())
            typeface = Typeface.MONOSPACE
            setTextIsSelectable(true)
            setPadding(dp(16), dp(16), dp(16), dp(16))
            background = background(0xffe9eee9.toInt(), 12)
        }
    }

    private fun dp(value: Int) = dp(value.toFloat())
    private fun dp(value: Float) = (value * resources.displayMetrics.density).roundToInt()
    private fun background(color: Int, radius: Int) = GradientDrawable().apply {
        setColor(color)
        cornerRadius = dp(radius).toFloat()
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        engine = Runtime(this).apply {
            onSnapshot = { applySnapshot(it) }
            onError = { status.text = it }
        }
        val page = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(0xffeef2ef.toInt())
        }
        val bar = LinearLayout(this).apply {
            gravity = Gravity.CENTER_VERTICAL
            setPadding(dp(20), dp(10), dp(20), dp(10))
        }
        bar.addView(TextView(this).apply {
            text = "TemplateX · Android"
            textSize = 20f
            setTextColor(0xff173b36.toInt())
        }, LinearLayout.LayoutParams(0, dp(48), 1f))
        bar.addView(Button(this).apply {
            text = "重置"
            setOnClickListener { reset() }
        })
        page.addView(bar)
        val body = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(16), dp(16), dp(16), dp(24))
            addView(card, LinearLayout.LayoutParams(-1, 1))
            addView(status)
            addView(expressions, LinearLayout.LayoutParams(-1, -2))
        }
        page.addView(ScrollView(this).apply { addView(body) }, LinearLayout.LayoutParams(-1, 0, 1f))
        setContentView(page)
        try {
            template = assets.open("card.json").use { it.readBytes() }
            reset()
        } catch (error: Exception) { status.text = error.toString() }
        card.addOnLayoutChangeListener { _, left, _, right, _, oldLeft, _, oldRight, _ ->
            if (right - left != oldRight - oldLeft && right > left) renderCard()
        }
        card.post { renderCard() }
    }

    private fun reset() {
        val json = template ?: return
        val runtime = engine ?: return
        try {
            runtime.load(json, if (card.width > 0) card.width / resources.displayMetrics.density else 390f)
        } catch (error: Exception) { status.text = error.toString() }
    }

    private fun renderCard() {
        val runtime = engine ?: return
        if (card.width == 0 || template == null) return
        try {
            runtime.resize(card.width / resources.displayMetrics.density)
        } catch (error: Exception) { status.text = error.toString() }
    }

    private fun applySnapshot(result: JSONObject) {
        val runtime = engine ?: return
        try {
            val nodes = result.getJSONArray("nodes")
            val delta = result.optBoolean("delta", false)
            if (!delta) resolvedNodes.clear()
            val present = mutableSetOf<String>()
            var missingComponent: String? = null
            for (index in 0 until nodes.length()) {
                val node = nodes.getJSONObject(index)
                val id = node.getString("id")
                resolvedNodes[id] = node
                val button = node.getString("type") == "Button"
                val text = node.getString("type") == "Text"
                val image = node.getString("type") == "Image"
                val surface = node.getString("type") == "Card"
                val custom = runtime.components.supports(node.getString("type"))
                if (!button && !text && !image && !surface && !custom && node.getString("type") !in setOf("View", "Row", "Column", "List")) {
                    missingComponent = node.getString("type")
                    continue
                }
                if (!button && !text && !image && !surface && !custom && !id.endsWith("/row")) continue
                present.add(id)
                val child = views.getOrPut(id) {
                    val view = when {
                        button -> Button(this).apply {
                            setOnClickListener { clicked ->
                                if (engine != null) try {
                                    // Read the latest opaque handle, never capture a render-time value.
                                    engine?.dispatch(clicked.tag as String)
                                } catch (error: Exception) { status.text = error.toString() }
                            }
                        }
                        text -> NativeTextView(this, runtime.textMeasurer)
                        image -> NativeImageView(this, imageLoader)
                        surface -> NativeCardView(this)
                        custom -> runtime.components.create(this, node) ?: View(this)
                        else -> View(this)
                    }
                    card.addView(view)
                    view
                }
                child.layoutParams = FrameLayout.LayoutParams(
                    dp(node.getDouble("width").toFloat()), dp(node.getDouble("height").toFloat())
                ).apply {
                    leftMargin = dp(node.getDouble("x").toFloat())
                    topMargin = dp(node.getDouble("y").toFloat())
                }
                if (custom) {
                    runtime.components.update(child, node)
                } else if (child is NativeTextView) {
                    child.configure(node)
                } else if (child is NativeImageView) {
                    child.configure(node)
                } else if (child is NativeCardView) {
                    // Platform-owned Card appearance is configured by NativeCardView.
                } else if (child is TextView) {
                    child.text = node.getString("text")
                    child.setPadding(0, 0, 0, 0)
                    child.gravity = if (button) Gravity.CENTER else Gravity.CENTER_VERTICAL
                    child.textSize = node.getDouble("fontSize").toFloat()
                    child.maxLines = 2
                    child.setTextColor(0xff173b36.toInt())
                    if (id == "headline") child.setTypeface(null, Typeface.BOLD)
                    if (child is Button) {
                        child.tag = node.getString("action")
                        child.isEnabled = !node.getBoolean("disabled") && node.getString("action").isNotEmpty()
                        child.isAllCaps = false
                        child.background = background(if (id == "refresh") 0xffe9eee9.toInt() else 0xff245d4c.toInt(), 10)
                        child.setTextColor(if (id == "refresh") 0xff245d4c.toInt() else Color.WHITE)
                    }
                } else child.background = background(0xfff2f5f1.toInt(), 12)
            }
            if (!delta) {
                for (id in views.keys.toList()) if (id !in present) card.removeView(views.remove(id))
            } else {
                val removed = result.optJSONArray("removed")
                if (removed != null) for (index in 0 until removed.length()) {
                    val id = removed.getString(index)
                    resolvedNodes.remove(id)
                    views.remove(id)?.let(card::removeView)
                }
            }
            card.layoutParams = card.layoutParams.apply { height = dp(result.getDouble("height").toFloat()) }
            status.text = missingComponent?.let { "Missing native component: $it" }
                ?: "Engine/Layout 后台队列 → UI · 数据版本 ${result.getLong("revision")}\n刷新使用本地模拟数据"
            showExpressions(resolvedNodes)
        } catch (error: Exception) { status.text = error.toString() }
    }

    private fun showExpressions(resolved: Map<String, JSONObject>) {
        val root = JSONObject(template!!.toString(Charsets.UTF_8)).getJSONObject("template").getJSONObject("root")
        val children = root.getJSONArray("children")
        val definitions = (0 until children.length()).associate {
            val node = children.getJSONObject(it)
            node.getString("id") to node
        }
        val headline = definitions.getValue("headline").getJSONObject("props").getString("text")
        val press = definitions.getValue("edit").getJSONObject("events").getJSONObject("press").getJSONObject("params")
        // Show source and C++ results only; the Android renderer never evaluates expressions.
        expressions.text = """
            表达式观察（C++ 求值）

            文本 / 空值兜底
            $headline
            → ${resolved["headline"]?.getString("text")}

            事件 / 点击时求值
            ${press.getString("clicks")}
            ${press.getString("status")}
            → ${resolved["status"]?.getString("text")}
            连续点击“修改标题”：奇数 / 偶数提示交替。所有参数读取同一次点击前的状态。

            布局 / 三元表达式
            ${root.getJSONObject("style").getString("gap")}
            点击“刷新列表”：三项变两项，C++ 重新求值后交给 Yoga 布局。
        """.trimIndent()
    }

    override fun onDestroy() {
        engine?.close()
        imageLoader.close()
        engine = null
        super.onDestroy()
    }
}
