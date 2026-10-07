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
    private var previousCrossSize = 0.0
    private val measuredSizes = linkedMapOf<String, Pair<Double, Double>>()
    private var itemPositions: Map<String, Int> = emptyMap()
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
            addItemDecoration(object : RecyclerView.ItemDecoration() {
                override fun getItemOffsets(outRect: android.graphics.Rect, child: View, parent: RecyclerView, state: RecyclerView.State) {
                    val position = parent.getChildAdapterPosition(child)
                    val gap = (node.typed.gap * density).roundToInt()
                    if (position >= 0 && position < items.size - 1) {
                        if (isHorizontal) outRect.right = gap else outRect.bottom = gap
                    }
                }
            })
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
            val recycler = view as? RecyclerView
            val manager = recycler?.layoutManager as? LinearLayoutManager
            val firstVisible = manager?.findFirstVisibleItemPosition() ?: -1
            val orientationChanged = previousOrientation != node.typed.listProperties.orientation
            val crossSize = if (isHorizontal) node.height else node.width
            if (orientationChanged || crossSize != previousCrossSize) measuredSizes.clear()
            previousCrossSize = crossSize
            if (metadataChanged) itemPositions = items.mapIndexed { index, item -> item.id to index }.toMap()
            val currentKeys = itemPositions.keys
            val lastVisible = manager?.findLastVisibleItemPosition() ?: -1
            val survivingPosition = (firstVisible..lastVisible).firstOrNull {
                previousItems.getOrNull(it)?.id in currentKeys
            } ?: firstVisible
            val oldAnchor = previousItems.getOrNull(survivingPosition)?.id
            val anchorView = manager?.findViewByPosition(survivingPosition)
            val anchorOffset = if (isHorizontal) (anchorView?.left ?: 0) - (recycler?.paddingLeft ?: 0)
                else (anchorView?.top ?: 0) - (recycler?.paddingTop ?: 0)
            if (metadataChanged) {
                measuredSizes.keys.retainAll(currentKeys)
                adapter.retainIds(currentKeys)
            }
            val resized = linkedSetOf<String>()
            for (id in node.children) {
                val width = cellWidth?.invoke(id) ?: 0.0
                val height = cellHeight?.invoke(id) ?: 0.0
                if (width > 0 && height > 0 && measuredSizes[id] != (width to height)) {
                    measuredSizes[id] = width to height
                    resized.add(id)
                }
            }
            val currentChildren = node.children.toSet()
            val newlyAvailable = currentChildren - availableChildren
            previousItems = items.toList()
            previousOrientation = node.typed.listProperties.orientation
            availableChildren = currentChildren
            (view as? RecyclerView)?.let { recycler ->
                val padding = (node.typed.padding * density).roundToInt()
                val widths = border.widths()
                recycler.setPadding(padding + widths[3].roundToInt(), padding + widths[0].roundToInt(),
                    padding + widths[1].roundToInt(), padding + widths[2].roundToInt())
                recycler.invalidateItemDecorations()
                val manager = recycler.layoutManager as LinearLayoutManager
                val orientation = if (isHorizontal) RecyclerView.HORIZONTAL else RecyclerView.VERTICAL
                if (manager.orientation != orientation) manager.orientation = orientation
                if (metadataChanged) {
                    adapter.resetWindow()
                    adapter.notifyDataSetChanged()
                    val anchor = items.indexOfFirst { it.id == oldAnchor }
                    val position = if (orientationChanged) 0 else if (anchor >= 0) anchor else firstVisible.coerceIn(0, (items.size - 1).coerceAtLeast(0))
                    manager.scrollToPositionWithOffset(position, if (orientationChanged) 0 else anchorOffset)
                    adapter.requestVisibleWindow(position, position, 0)
                }
                else if ((newlyAvailable + resized).isNotEmpty()) {
                    val positions = (newlyAvailable + resized).mapNotNull { itemPositions[it] }
                    recycler.post {
                        for (position in positions) {
                            if (position < adapter.itemCount && itemId(position) in node.children)
                                adapter.notifyItemChanged(position)
                        }
                    }
                }
            }
            if (node.children.isEmpty()) {
                adapter.resetWindow()
                (view as? RecyclerView)?.let { (it.layoutManager as? LinearLayoutManager)?.scrollToPositionWithOffset(0, 0) }
            }
            adapter.requestInitialWindow()
        }
    }

    override fun release() {
        (view as? RecyclerView)?.adapter = null
        measuredSizes.clear()
        super.release()
    }

    private inner class CellAdapter : RecyclerView.Adapter<CellHolder>() {
        private val types = linkedMapOf<String, Int>()
        private val stableIds = linkedMapOf<String, Long>()
        private var nextStableId = 1L
        private var requestedFirst = -1
        private var requestedCount = 16
        private var pendingWindow: Pair<Int, Int>? = null
        private var frameScheduled = false
        fun resetWindow() { requestedFirst = -1; pendingWindow = null }
        fun retainIds(keys: Set<String>) { stableIds.keys.retainAll(keys) }
        init { setHasStableIds(true) }
        fun requestInitialWindow() {
            if (items.isNotEmpty() && requestedFirst < 0) {
                requestedFirst = 0
                requestWindow?.invoke(node.id, 0, 16)
            }
        }
        fun requestVisibleWindow(first: Int, last: Int, direction: Int) {
            if (first < 0 || last < 0 || items.isEmpty()) return
            val movement = if (direction != 0) direction else 1
            val count = minOf(32, maxOf(16, last - first + 9))
            if (requestedFirst >= 0 && first >= requestedFirst + (if (movement < 0) 4 else 0) &&
                last < requestedFirst + requestedCount - (if (movement > 0) 4 else 0)) return
            val next = maxOf(0, if (movement > 0) first - 2 else last - count + 3)
            if (next == requestedFirst && count == requestedCount) return
            if (requestedFirst >= 0 && first >= requestedFirst && last < requestedFirst + requestedCount) {
                pendingWindow = next to count
                val recycler = view as? RecyclerView ?: return
                if (!frameScheduled) {
                    frameScheduled = true
                    recycler.postOnAnimation {
                        frameScheduled = false
                        val pending = pendingWindow
                        pendingWindow = null
                        if (recycler.adapter === this && pending != null) applyWindow(pending.first, pending.second)
                    }
                }
            } else {
                pendingWindow = null
                applyWindow(next, count)
            }
        }

        private fun applyWindow(first: Int, count: Int) {
            if (first == requestedFirst && count == requestedCount) return
            requestedFirst = first
            requestedCount = count
            requestWindow?.invoke(node.id, first, count)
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
            val alreadyBound = holder.boundId == id && holder.container.childCount > 0
            if (!alreadyBound) holder.container.removeAllViews()
            holder.boundId = id
            val height = ((cellHeight?.invoke(id)?.takeIf { it > 0 } ?: measuredSizes[id]?.second ?: items[position].estimatedHeight) * density).roundToInt().coerceAtLeast(1)
            val width = ((cellWidth?.invoke(id)?.takeIf { it > 0 } ?: measuredSizes[id]?.first ?: items[position].estimatedWidth) * density).roundToInt().coerceAtLeast(1)
            val itemWidth = if (isHorizontal) width else ViewGroup.LayoutParams.MATCH_PARENT
            holder.itemView.layoutParams = RecyclerView.LayoutParams(itemWidth, height)
            if (alreadyBound) {
                holder.container.getChildAt(0).layoutParams = FrameLayout.LayoutParams(itemWidth, height)
                return
            }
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
