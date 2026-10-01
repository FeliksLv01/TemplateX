package com.templatex.android

import android.content.Context
import android.view.View
import android.view.ViewGroup
import android.widget.FrameLayout
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import kotlin.math.roundToInt

internal class TXListUI(node: TXRenderNode, border: TXBorderDrawable, private val density: Float) : TXPlatformUI(node, border) {
    val isVirtual: Boolean get() = node.virtualList
    private val isHorizontal: Boolean get() = node.typed.listProperties.orientation == "horizontal"
    var cellView: ((String) -> View?)? = null
    var cellHeight: ((String) -> Double)? = null
    var cellWidth: ((String) -> Double)? = null
    var requestWindow: ((String, Int, Int) -> Unit)? = null
    private val items: List<TXListItem> get() = node.listItems
    private var previousItems: List<TXListItem> = emptyList()
    private var availableChildren: Set<String> = emptySet()
    private var previousOrientation = "vertical"
    private fun itemId(position: Int): String = items[position].id
    private fun itemType(position: Int): String = items[position].type
    private val adapter = CellAdapter()

    override fun makeView(context: Context, runtime: Runtime, imageLoader: ImageLoader): View =
        if (isVirtual) RecyclerView(context).apply {
            layoutManager = LinearLayoutManager(context, if (isHorizontal) RecyclerView.HORIZONTAL else RecyclerView.VERTICAL, false)
                .apply { isItemPrefetchEnabled = true }
            adapter = this@TXListUI.adapter
            itemAnimator = null
            setItemViewCacheSize(4)
            overScrollMode = View.OVER_SCROLL_IF_CONTENT_SCROLLS
            addOnScrollListener(object : RecyclerView.OnScrollListener() {
                override fun onScrolled(recyclerView: RecyclerView, dx: Int, dy: Int) {
                    val manager = recyclerView.layoutManager as? LinearLayoutManager ?: return
                    val first = manager.findFirstVisibleItemPosition()
                    val last = manager.findLastVisibleItemPosition()
                    val direction = if (isHorizontal) dx else dy
                    recyclerView.post {
                        if (recyclerView.adapter === this@TXListUI.adapter && !runtime.isClosed)
                            this@TXListUI.adapter.requestVisibleWindow(first, last, direction)
                    }
                }
            })
        } else super.makeView(context, runtime, imageLoader)

    override fun updateComponent(runtime: Runtime) {
        if (isVirtual) {
            val metadataChanged = previousItems != items || previousOrientation != node.typed.listProperties.orientation
            val currentChildren = node.children.toSet()
            val newlyAvailable = currentChildren - availableChildren
            previousItems = items.toList()
            previousOrientation = node.typed.listProperties.orientation
            availableChildren = currentChildren
            (view as? RecyclerView)?.let { recycler ->
                val manager = recycler.layoutManager as LinearLayoutManager
                val orientation = if (isHorizontal) RecyclerView.HORIZONTAL else RecyclerView.VERTICAL
                if (manager.orientation != orientation) manager.orientation = orientation
                if (metadataChanged) adapter.notifyDataSetChanged()
                else if (newlyAvailable.isNotEmpty()) {
                    val positions = (0 until adapter.itemCount).filter { itemId(it) in newlyAvailable }
                    recycler.post {
                        for (position in positions) {
                            if (position < adapter.itemCount && itemId(position) in node.children)
                                adapter.notifyItemChanged(position)
                        }
                    }
                }
            }
            if (node.children.isEmpty()) adapter.resetWindow()
            adapter.requestInitialWindow()
        }
    }

    override fun release() {
        (view as? RecyclerView)?.adapter = null
        super.release()
    }

    private inner class CellAdapter : RecyclerView.Adapter<CellHolder>() {
        private val types = linkedMapOf<String, Int>()
        private val stableIds = linkedMapOf<String, Long>()
        private var nextStableId = 1L
        private var requestedFirst = -1
        fun resetWindow() { requestedFirst = -1 }
        init { setHasStableIds(true) }
        fun requestInitialWindow() {
            if (items.isNotEmpty() && requestedFirst < 0) {
                requestedFirst = 0
                requestWindow?.invoke(node.id, 0, 16)
            }
        }
        fun requestVisibleWindow(first: Int, last: Int, direction: Int) {
            if (first < 0 || last < 0 || items.isEmpty()) return
            val movement = when {
                direction != 0 -> direction
                first >= requestedFirst + 8 -> 1
                last < requestedFirst + 8 -> -1
                else -> 0
            }
            val next = when {
                requestedFirst < 0 -> (first / 8) * 8
                movement < 0 && first < requestedFirst + 3 && requestedFirst > 0 ->
                    maxOf(last - 15, minOf((first / 8) * 8, requestedFirst - 8))
                movement > 0 && last >= requestedFirst + 12 && requestedFirst + 16 < items.size ->
                    minOf(first, maxOf((first / 8) * 8, requestedFirst + 8))
                else -> return
            }
            if (next == requestedFirst) return
            requestedFirst = next
            requestWindow?.invoke(node.id, next, 16)
        }

        override fun getItemCount() = items.size
        override fun getItemId(position: Int): Long = stableIds.getOrPut(itemId(position)) { nextStableId++ }
        override fun getItemViewType(position: Int): Int {
            val type = itemType(position)
            return types.getOrPut(type) { types.size }
        }

        override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): CellHolder =
            CellHolder(FrameLayout(parent.context).apply { clipChildren = false; clipToPadding = false })

        override fun onBindViewHolder(holder: CellHolder, position: Int) {
            val id = itemId(position)
            if (holder.boundId == id && holder.container.childCount > 0) return
            holder.container.removeAllViews()
            holder.boundId = id
            val height = ((cellHeight?.invoke(id)?.takeIf { it > 0 } ?: items[position].estimatedHeight) * density).roundToInt().coerceAtLeast(1)
            val width = ((cellWidth?.invoke(id)?.takeIf { it > 0 } ?: items[position].estimatedWidth) * density).roundToInt().coerceAtLeast(1)
            val itemWidth = if (isHorizontal) width else ViewGroup.LayoutParams.MATCH_PARENT
            holder.itemView.layoutParams = RecyclerView.LayoutParams(itemWidth, height)
            cellView?.invoke(id)?.let { content ->
                (content.parent as? ViewGroup)?.removeView(content)
                holder.container.addView(content, FrameLayout.LayoutParams(itemWidth, height))
            }
        }
        override fun onViewRecycled(holder: CellHolder) {
            holder.container.removeAllViews()
            holder.boundId = null
        }
    }

    private class CellHolder(val container: FrameLayout) : RecyclerView.ViewHolder(container) {
        var boundId: String? = null
    }
}
