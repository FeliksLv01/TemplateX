package com.templatex.demo

import android.app.Activity
import android.content.Intent
import android.graphics.Color
import android.os.Bundle
import android.view.Gravity
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import kotlin.math.roundToInt

class DemoListActivity : Activity() {
    data class Sample(val file: String, val title: String, val detail: String)

    companion object {
        val samples = listOf(
            Sample("check-box.json", "CheckBox · 圆形与方形", "勾选、半选、禁用与状态同步"),
            Sample("text-field.json", "单行输入", "状态同步、中文输入与外部赋值"),
            Sample("meal-order.json", "订餐推荐 · 新引擎", "JSON 日期选择、横向餐品与预订状态"),
            Sample("meal-pickup.json", "取餐卡 · 新引擎", "JSON 图片、半透明遮罩与状态切换"),
            Sample("card.json", "Daily Brief", "状态、表达式与事件更新"),
            Sample("list-stress.json", "List 更新与尺寸", "120 行图片、插入、倒序、动态行高"),
            Sample("scroll.json", "独立 Scroll", "固定视口、双向滚动与嵌套内容"),
            Sample("typed-list.json", "类型化 List", "按 type 绑定子组件"),
            Sample("virtual-list.json", "长列表与预载", "120 行滚动，按窗口创建 cell"),
            Sample("rich-list.json", "复杂 List", "远端图片、点击、嵌套、边框与阴影"),
            Sample("horizontal-list.json", "横向 List", "横向滚动、图片与 cell 复用"),
            Sample("view-text-image.json", "图片", "远程加载、占位与动态替换"),
            Sample("nested-events.json", "嵌套事件", "捕获、冒泡与命中区域"),
            Sample("rounded-card.json", "圆角卡片", "裁剪与阴影"),
            Sample("border-radius.json", "边框与圆角", "四边与四角"),
            Sample("theme.json", "Hi 主题色与字号", "全局注入、深浅色切换与字体重布局"),
            Sample("shadow-layers.json", "多层阴影", "外阴影与内阴影"),
        )
    }

    private fun dp(value: Int) = (value * resources.displayMetrics.density).roundToInt()

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val page = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(0xffeef2ef.toInt())
            setPadding(dp(16), dp(16), dp(16), dp(16))
        }
        page.addView(TextView(this).apply {
            text = "TemplateX 示例"
            textSize = 24f
            setTextColor(0xff173b36.toInt())
            setPadding(dp(8), dp(8), dp(8), dp(16))
        })
        val rows = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        samples.forEach { sample ->
            rows.addView(LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                setPadding(dp(12), dp(8), dp(12), dp(8))
                addView(Button(this@DemoListActivity).apply {
                    text = sample.title
                    isAllCaps = false
                    gravity = Gravity.CENTER_VERTICAL
                    setOnClickListener {
                        startActivity(Intent(this@DemoListActivity, MainActivity::class.java).putExtra("sample", sample.file))
                    }
                })
                addView(TextView(this@DemoListActivity).apply {
                    text = sample.detail
                    textSize = 13f
                    setTextColor(Color.DKGRAY)
                    setPadding(dp(12), 0, 0, dp(8))
                })
            })
        }
        page.addView(ScrollView(this).apply { addView(rows) }, LinearLayout.LayoutParams(-1, 0, 1f))
        setContentView(page)
    }
}
