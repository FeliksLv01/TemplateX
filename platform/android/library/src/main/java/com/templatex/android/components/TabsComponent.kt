package com.templatex.android

import android.content.Context
import android.graphics.Typeface
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.widget.FrameLayout
import android.widget.HorizontalScrollView
import android.widget.LinearLayout
import android.widget.TextView
import androidx.recyclerview.widget.RecyclerView
import androidx.viewpager.widget.PagerAdapter
import androidx.viewpager.widget.ViewPager
import org.json.JSONObject
import kotlin.math.roundToInt

internal class TabsComponent(node: RenderNode, border: BorderDrawable, private val density: Float) : ControlComponent(node, border) {
    private val pages = mutableListOf<View>()
    private lateinit var pagerView: ViewPager
    private lateinit var tabBar: HorizontalScrollView
    private lateinit var tabRow: LinearLayout

    var setPageWindowActive: ((String, Boolean) -> Unit)? = null
    var windowActive = true
        set(value) {
            field = value
            updatePageWindows()
        }

    private var visiblePageIndices = setOf(0)
    private var pageWindowStates = emptyMap<String, Boolean>()

    private fun updatePageWindows() {
        val nextStates = node.children.mapIndexed { index, page ->
            page to (windowActive && index in visiblePageIndices)
        }.toMap()
        val changes = nextStates.filter { (page, active) -> pageWindowStates[page] != active }
        pageWindowStates = nextStates

        // Collapse outgoing windows before requesting cells for incoming pages.
        changes.filterValues { !it }.keys.forEach { setPageWindowActive?.invoke(it, false) }
        changes.filterValues { it }.keys.forEach { setPageWindowActive?.invoke(it, true) }
    }

    private var lastSelectedProperty: Int? = null
    private var selectedIndex = 0
    private var updating = false

    private fun dp(value: Int) = (density * value).roundToInt()

    private val adapter = object : PagerAdapter() {
        override fun getCount() = pages.size

        override fun instantiateItem(container: ViewGroup, position: Int): Any {
            val page = pages[position]
            val frame = FrameLayout(container.context)
            frame.addView(page)
            container.addView(frame)
            return frame
        }

        override fun destroyItem(container: ViewGroup, position: Int, item: Any) {
            val frame = item as FrameLayout
            frame.removeAllViews()
            container.removeView(frame)
        }

        override fun getItemPosition(item: Any): Int {
            val index = pages.indexOf((item as FrameLayout).getChildAt(0))
            return if (index < 0) POSITION_NONE else index
        }

        override fun isViewFromObject(view: View, item: Any) = view === item
    }

    fun insertPage(index: Int, page: View) {
        if (pages.getOrNull(index) === page) return
        pages.add(index, page)
        refreshPages()
    }

    fun removePage(page: View) {
        if (pages.remove(page)) refreshPages()
    }

    private fun refreshPages() {
        updating = true
        try {
            adapter.notifyDataSetChanged()
        } finally {
            updating = false
        }
    }

    override fun makeView(context: Context, runtime: TemplateEngine, imageLoader: TemplateImageLoader): View {
        tabRow = LinearLayout(context).apply { setPadding(dp(12), 0, dp(12), 0) }
        tabBar = HorizontalScrollView(context).apply {
            isHorizontalScrollBarEnabled = false
            addView(tabRow)
        }

        pagerView = object : ViewPager(context) {
            override fun canScroll(view: View, checkView: Boolean, dx: Int, x: Int, y: Int): Boolean {
                if (checkView && view is RecyclerView && view.layoutManager?.canScrollHorizontally() == true) return true
                return super.canScroll(view, checkView, dx, x, y)
            }
        }.apply {
            id = View.generateViewId()
            adapter = this@TabsComponent.adapter
            addOnPageChangeListener(pageListener)
        }
        return LinearLayout(context).apply {
            orientation = LinearLayout.VERTICAL
            addView(tabBar, -1, dp(44))
            addView(pagerView, LinearLayout.LayoutParams(-1, 0, 1f))
        }
    }

    private val pageListener = object : ViewPager.SimpleOnPageChangeListener() {
        override fun onPageScrolled(position: Int, positionOffset: Float, positionOffsetPixels: Int) {
            val visible = if (positionOffset == 0f) setOf(position) else setOf(position, position + 1)
            if (visiblePageIndices == visible) return
            visiblePageIndices = visible
            updatePageWindows()
        }

        override fun onPageSelected(position: Int) {
            if (updating || selectedIndex == position) return
            selectedIndex = position
            paintTitles()
            onControlEvent?.invoke(node.typed.tabsProperties.changeAction, JSONObject().put("index", position))
        }
    }

    override fun updateComponent(runtime: TemplateEngine) {
        val props = node.typed.tabsProperties
        val height = (props.tabBarHeight.coerceAtLeast(28.0) * density).roundToInt()
        if (tabBar.layoutParams.height != height) tabBar.layoutParams = tabBar.layoutParams.apply { this.height = height }
        updateTabLabels(props.titles)
        syncSelectedIndex(props.selectedIndex)
        updatePageWindows()
        paintTitles()
    }

    private fun updateTabLabels(rawTitles: String) {
        val labels = rawTitles.split(',').map(String::trim).filter(String::isNotEmpty)
        while (tabRow.childCount > pages.size) tabRow.removeViewAt(tabRow.childCount - 1)

        for (index in pages.indices) {
            val tab = tabRow.getChildAt(index) as? FrameLayout ?: createTab(index)
            (tab.getChildAt(0) as TextView).text = labels.getOrNull(index) ?: "Tab ${index + 1}"
        }
    }

    private fun createTab(index: Int): FrameLayout {
        val context = tabBar.context
        val tab = FrameLayout(context)
        val label = TextView(context).apply {
            gravity = Gravity.CENTER
            setPadding(dp(10), 0, dp(10), 0)
        }
        tab.addView(label, -2, -1)
        val indicatorLayout = FrameLayout.LayoutParams(dp(22), dp(3), Gravity.BOTTOM or Gravity.CENTER_HORIZONTAL)
        tab.addView(View(context), indicatorLayout)
        tab.setOnClickListener { pagerView.setCurrentItem(index, true) }

        tabRow.addView(tab, LinearLayout.LayoutParams(-2, -1).apply { rightMargin = dp(6) })
        return tab
    }

    private fun syncSelectedIndex(property: Int) {
        val target = property.coerceIn(0, (pages.size - 1).coerceAtLeast(0))
        if (lastSelectedProperty == target && selectedIndex in pages.indices) return
        lastSelectedProperty = target
        selectedIndex = target

        // A selection echo can arrive while the pager is still settling.
        if (pagerView.currentItem == target) return
        visiblePageIndices = setOf(target)
        updating = true
        try {
            pagerView.setCurrentItem(target, false)
        } finally {
            updating = false
        }
    }

    private fun paintTitles() {
        val props = node.typed.tabsProperties
        for (index in 0 until tabRow.childCount) {
            val active = selectedIndex == index
            val frame = tabRow.getChildAt(index) as FrameLayout
            (frame.getChildAt(0) as TextView).apply {
                textSize = if (active) 16f else 15f
                setTypeface(null, if (active) Typeface.BOLD else Typeface.NORMAL)
                setTextColor(txColor(if (active) props.activeTextColor else props.inactiveTextColor))
            }
            frame.getChildAt(1).apply {
                visibility = if (active) View.VISIBLE else View.INVISIBLE
                setBackgroundColor(txColor(props.indicatorColor))
            }
            if (active) tabBar.post { tabBar.smoothScrollTo(frame.left - (tabBar.width - frame.width) / 2, 0) }
        }
    }

    override fun release() {
        if (::pagerView.isInitialized) {
            pagerView.clearOnPageChangeListeners()
            pagerView.adapter = null
        }
        pages.clear()
        super.release()
    }
}
