package com.templatex.demo

import android.app.Activity
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.BitmapFactory
import android.graphics.drawable.BitmapDrawable
import android.graphics.drawable.GradientDrawable
import android.os.Bundle
import android.view.Gravity
import android.widget.Button
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import org.json.JSONObject
import kotlin.math.roundToInt
import com.templatex.android.Runtime
import com.templatex.android.NativeRenderer
import com.templatex.android.ImageLoader
import com.templatex.android.ImageLoadTask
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
    private var renderer: NativeRenderer? = null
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
            onBatch = { batch ->
                renderer?.apply(batch)
                status.text = "Engine/Layout → 增量 UI 操作 · 刷新使用本地模拟数据"
                showExpressions()
            }
            onError = { status.text = it }
        }
        renderer = NativeRenderer(card, engine!!, imageLoader)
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

    private fun showExpressions() {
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
            → ${renderer?.resolvedNode("headline")?.getString("text")}

            事件 / 点击时求值
            ${press.getString("clicks")}
            ${press.getString("status")}
            → ${renderer?.resolvedNode("status")?.getString("text")}
            连续点击“修改标题”：奇数 / 偶数提示交替。所有参数读取同一次点击前的状态。

            布局 / 三元表达式
            ${root.getJSONObject("style").getString("gap")}
            点击“刷新列表”：三项变两项，C++ 重新求值后交给 Yoga 布局。
        """.trimIndent()
    }

    override fun onDestroy() {
        engine?.close()
        renderer?.close()
        renderer = null
        imageLoader.close()
        engine = null
        super.onDestroy()
    }
}
