package com.templatex.demo

import android.app.Activity
import android.graphics.Color
import android.graphics.Typeface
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

class MainActivity : Activity() {
    private var engine: Runtime? = null
    private var template: ByteArray? = null
    private var sampleName = "card.json"
    private var renderer: NativeRenderer? = null
    private val imageLoader by lazy { GlideImageLoader(this) }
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

    private fun updatePreviewHostAppearance() {
        card.background = if (sampleName == "rounded-card.json" || sampleName == "border-radius.json" || sampleName == "shadow-layers.json") null else background(Color.WHITE, 20)
        card.clipChildren = false
        card.clipToPadding = false
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        sampleName = intent.getStringExtra("sample") ?: if (intent.getBooleanExtra("shadowDemo", false)) "shadow-layers.json"
                     else if (intent.getBooleanExtra("borderDemo", false)) "border-radius.json"
                     else if (intent.getBooleanExtra("roundingDemo", false)) "rounded-card.json"
                     else if (intent.getBooleanExtra("imageDemo", false)) "view-text-image.json" else "card.json"
        ExampleThemeTokenProvider.initialize(assets)
        com.templatex.android.TemplateXConfiguration.configure(ExampleThemeTokenProvider)
        engine = Runtime(this).apply {
            onBatch = { batch ->
                renderer?.apply(batch)
                if (sampleName == "check-box.json") {
                    status.text = "点击切换勾选，或尝试外部全选和禁用。"
                    expressions.text = ""
                } else if (sampleName == "text-field.json") {
                    status.text = "输入内容后，可在下方查看当前值；也可以尝试清空、禁用和只读。"
                    expressions.text = ""
                } else if (sampleName == "card.json") {
                    status.text = "Engine/Layout → 增量 UI 操作 · 刷新使用本地模拟数据"
                    showExpressions()
                } else if (sampleName == "theme.json") {
                    status.text = "Example · 全局主题配置 · 切换保留交互状态"
                    expressions.text = ""
                } else if (sampleName == "rounded-card.json") {
                    status.text = "圆角裁剪内容 · 阴影保留在卡片外侧"
                    expressions.text = ""
                } else if (sampleName == "border-radius.json") {
                    status.text = "View / Text / Image · 四边与四角"
                    expressions.text = ""
                } else if (sampleName == "shadow-layers.json") {
                    status.text = "View / Image · 多层外阴影与内阴影"
                    expressions.text = ""
                } else if (sampleName in listOf("scroll.json", "list-stress.json", "typed-list.json", "virtual-list.json", "rich-list.json", "horizontal-list.json")) {
                    status.text = when (sampleName) {
                        "scroll.json" -> "独立 Scroll · 固定视口内的横向与纵向滚动"
                        "rich-list.json" -> "复杂 cell · 远端图片、点击、嵌套、边框与阴影"
                        "horizontal-list.json" -> "横向列表 · 图片、点击与复用"
                        else -> "按 type 复用子组件 · 按需创建与相邻预载"
                    }
                    expressions.text = ""
                } else {
                    status.text = "远程图片 · HTTPS 加载与动态替换"
                    expressions.text = ""
                }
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
        bar.addView(Button(this).apply {
            text = "返回"
            setOnClickListener { finish() }
        })
        bar.addView(TextView(this).apply {
            text = DemoListActivity.samples.firstOrNull { it.file == sampleName }?.title ?: "TemplateX"
            textSize = 20f
            setTextColor(0xff173b36.toInt())
        }, LinearLayout.LayoutParams(0, dp(48), 1f))
        bar.addView(Button(this).apply {
            text = "重置"
            setOnClickListener { reset() }
        })
        page.addView(bar)
        if (sampleName == "theme.json") {
            page.addView(LinearLayout(this).apply {
                addView(Button(this@MainActivity).apply {
                    text = "深浅色"
                    setOnClickListener {
                        ExampleThemeTokenProvider.isDark = !ExampleThemeTokenProvider.isDark
                        com.templatex.android.TemplateXConfiguration.refreshTheme()
                    }
                })
                addView(Button(this@MainActivity).apply {
                    text = "字号"
                    setOnClickListener {
                        ExampleThemeTokenProvider.scale = if (ExampleThemeTokenProvider.scale == 1f) 1.25f else 1f
                        com.templatex.android.TemplateXConfiguration.refreshTheme()
                    }
                })
            })
        }
        val body = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            clipChildren = false
            clipToPadding = false
            setPadding(dp(16), dp(16), dp(16), dp(24))
            addView(card, LinearLayout.LayoutParams(-1, 1))
            addView(status)
            addView(expressions, LinearLayout.LayoutParams(-1, -2))
        }
        if (sampleName in listOf("scroll.json", "list-stress.json", "typed-list.json", "virtual-list.json", "rich-list.json", "horizontal-list.json")) {
            page.addView(body, LinearLayout.LayoutParams(-1, 0, 1f))
        } else {
            page.addView(ScrollView(this).apply {
                clipChildren = false
                clipToPadding = false
                addView(body)
            }, LinearLayout.LayoutParams(-1, 0, 1f))
        }
        setContentView(page)
        try {
            title = DemoListActivity.samples.firstOrNull { it.file == sampleName }?.title ?: "TemplateX"
            updatePreviewHostAppearance()
            template = assets.open(sampleName).use { it.readBytes() }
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
