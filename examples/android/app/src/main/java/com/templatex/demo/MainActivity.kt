package com.templatex.demo

import android.app.Activity
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.os.Bundle
import android.view.Gravity
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import org.json.JSONObject
import kotlin.math.roundToInt
import com.templatex.android.TemplateView

class MainActivity : Activity() {
    private var template: ByteArray? = null
    private var viewportHeight = 0
    private var sampleName = "card.json"
    private val isFullPage get() = sampleName == "music-home.txb"
    private val imageLoader by lazy { GlideImageLoader(this) }
    private val card by lazy { TemplateView(this, imageLoader) }
    private val status by lazy {
        TextView(this).apply {
            textSize = 12f
            setTextColor(0xff6b7280.toInt())
            gravity = Gravity.CENTER
            setPadding(0, dp(20), 0, dp(20))
        }
    }
    private val expressions by lazy {
        TextView(this).apply {
            textSize = 13f
            setTextColor(0xff18191c.toInt())
            typeface = Typeface.MONOSPACE
            setTextIsSelectable(true)
            setPadding(dp(16), dp(16), dp(16), dp(16))
            background = background(0xffffffff.toInt(), 12)
        }
    }

    private fun dp(value: Int) = dp(value.toFloat())
    private fun dp(value: Float) = (value * resources.displayMetrics.density).roundToInt()
    private fun background(color: Int, radius: Int) = GradientDrawable().apply {
        setColor(color)
        cornerRadius = dp(radius).toFloat()
    }

    private fun updatePreviewHostAppearance() {
        card.background = when (sampleName) {
            "music-home.txb", "rounded-card.json", "border-radius.json", "shadow-layers.json" -> null
            else -> background(Color.WHITE, 20)
        }
        card.clipChildren = false
        card.clipToPadding = false
    }

    private fun sampleStatus() = when (sampleName) {
        "check-box.json" -> "点击切换勾选，或尝试外部全选和禁用。"
        "text-field.json" -> "输入内容后，可在下方查看当前值；也可以尝试清空、禁用和只读。"
        "card.json" -> "Engine/Layout → 增量 UI 操作 · 刷新使用本地模拟数据"
        "theme.json" -> "Example · 全局主题配置 · 切换保留交互状态"
        "rounded-card.json" -> "圆角裁剪内容 · 阴影保留在卡片外侧"
        "border-radius.json" -> "View / Text / Image · 四边与四角"
        "shadow-layers.json" -> "View / Image · 多层外阴影与内阴影"
        "music-home.txb" -> ""
        "scroll.json" -> "独立 Scroll · 固定视口内的横向与纵向滚动"
        "rich-list.json" -> "复杂 cell · 远端图片、点击、嵌套、边框与阴影"
        "horizontal-list.json" -> "横向列表 · 图片、点击与复用"
        "list-stress.json", "typed-list.json", "virtual-list.json" -> "按 type 复用子组件 · 按需创建与相邻预载"
        else -> "远程图片 · HTTPS 加载与动态替换"
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        sampleName = intent.getStringExtra("sample") ?: when {
            intent.getBooleanExtra("shadowDemo", false) -> "shadow-layers.json"
            intent.getBooleanExtra("borderDemo", false) -> "border-radius.json"
            intent.getBooleanExtra("roundingDemo", false) -> "rounded-card.json"
            intent.getBooleanExtra("imageDemo", false) -> "view-text-image.json"
            else -> "card.json"
        }

        ExampleThemeTokenProvider.initialize(assets)
        com.templatex.android.TemplateConfiguration.configure(ExampleThemeTokenProvider)
        card.apply {
            onRendered = { _ ->
                status.text = sampleStatus()
                if (sampleName == "card.json") showExpressions() else expressions.text = ""
            }
            onError = { status.text = it }
        }
        val page = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(if (isFullPage) Color.WHITE else 0xfff5f6f8.toInt())
        }
        page.addView(createNavigationBar())
        if (sampleName == "theme.json") addThemeControls(page)
        addPreview(page)
        setContentView(page)

        try {
            title = DemoListActivity.samples.firstOrNull { it.file == sampleName }?.title ?: "TemplateX"
            updatePreviewHostAppearance()
            template = assets.open(sampleName).use { it.readBytes() }
            reset()
        } catch (error: Exception) { status.text = error.toString() }
    }

    private fun createNavigationBar(): LinearLayout {
        val navigationBar = LinearLayout(this).apply {
            gravity = Gravity.CENTER_VERTICAL
            setPadding(dp(20), dp(10), dp(20), dp(10))
        }
        navigationBar.addView(Button(this).apply {
            text = "返回"
            setOnClickListener { finish() }
        })
        navigationBar.addView(TextView(this).apply {
            text = DemoListActivity.samples.firstOrNull { it.file == sampleName }?.title ?: "TemplateX"
            textSize = 20f
            setTextColor(0xff18191c.toInt())
        }, LinearLayout.LayoutParams(0, dp(48), 1f))
        navigationBar.addView(Button(this).apply {
            text = "重置"
            setOnClickListener { reset() }
        })
        return navigationBar
    }

    private fun addThemeControls(page: LinearLayout) {
        page.addView(LinearLayout(this).apply {
            addView(Button(this@MainActivity).apply {
                text = "深浅色"
                setOnClickListener {
                    ExampleThemeTokenProvider.isDark = !ExampleThemeTokenProvider.isDark
                    com.templatex.android.TemplateConfiguration.refreshTheme()
                }
            })
            addView(Button(this@MainActivity).apply {
                text = "字号"
                setOnClickListener {
                    ExampleThemeTokenProvider.scale = if (ExampleThemeTokenProvider.scale == 1f) 1.25f else 1f
                    com.templatex.android.TemplateConfiguration.refreshTheme()
                }
            })
        })
    }

    private fun addPreview(page: LinearLayout) {
        val body = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            clipChildren = false
            clipToPadding = false
            if (!isFullPage) setPadding(dp(16), dp(16), dp(16), dp(24))
            addView(card, LinearLayout.LayoutParams(-1, -2))
            addView(status)
            if (!isFullPage) addView(expressions, LinearLayout.LayoutParams(-1, -2))
        }
        if (sampleName in listOf("music-home.txb", "scroll.json", "list-stress.json", "typed-list.json", "virtual-list.json", "rich-list.json", "horizontal-list.json")) {
            page.addView(body, LinearLayout.LayoutParams(-1, 0, 1f))
        } else {
            page.addView(ScrollView(this).apply {
                clipChildren = false
                clipToPadding = false
                addView(body)
            }, LinearLayout.LayoutParams(-1, 0, 1f))
        }
        if (isFullPage) body.addOnLayoutChangeListener { _, _, top, _, bottom, _, _, _, _ ->
            val height = ((bottom - top) / resources.displayMetrics.density).roundToInt()
            if (height > 0 && height != viewportHeight) {
                viewportHeight = height
                card.updateData(JSONObject().put("viewportHeight", height).toString())
            }
        }
    }

    private fun reset() {
        val bytes = template ?: return
        try {
            if (sampleName == "music-home.txb") {
                val data = assets.open("music-home.data.json").bufferedReader(Charsets.UTF_8).use { it.readText() }
                card.loadBinaryTemplate(bytes, data)
            } else {
                card.loadTemplate(bytes)
            }
            if (isFullPage && viewportHeight > 0) card.updateData(JSONObject().put("viewportHeight", viewportHeight).toString())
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
            → ${card.resolvedNode("headline")?.getString("text")}

            事件 / 点击时求值
            ${press.getString("clicks")}
            ${press.getString("status")}
            → ${card.resolvedNode("status")?.getString("text")}
            连续点击“修改标题”：奇数 / 偶数提示交替。所有参数读取同一次点击前的状态。

            布局 / 三元表达式
            ${root.getJSONObject("style").getString("gap")}
            点击“刷新列表”：三项变两项，C++ 重新求值后交给 Yoga 布局。
        """.trimIndent()
    }

    override fun onDestroy() {
        card.close()
        imageLoader.close()
        super.onDestroy()
    }
}
