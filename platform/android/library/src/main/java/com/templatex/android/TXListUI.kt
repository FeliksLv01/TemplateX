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
    private var viewportScheduled = false
    private var scrollDirection = 0

    private fun scheduleViewport(runtime: TXTemplateEngine) {
        val recycler = view as? RecyclerView ?: return
        if (viewportScheduled) return
        viewportScheduled = true
        recycler.post {
            viewportScheduled = false
            if (recycler.adapter === adapter && !runtime.isClosed) {
                val manager = recycler.layoutManager as? LinearLayoutManager ?: return@post
                for (index in 0 until recycler.childCount) {
                    val holder = recycler.getChildViewHolder(recycler.getChildAt(index)) as? CellHolder ?: continue
                    val position = holder.bindingAdapterPosition
                    if (position in items.indices && holder.container.childCount == 0) adapter.onBindViewHolder(holder, position)
                }
                adapter.requestVisibleWindow(manager.findFirstVisibleItemPosition(), manager.findLastVisibleItemPosition(), scrollDirection)
            }
        }
    }

    override fun makeView(context: Context, runtime: TXTemplateEngine, imageLoader: TXImageLoader): View =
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
                override fun onScrollStateChanged(recyclerView: RecyclerView, newState: Int) {
                    if (newState == RecyclerView.SCROLL_STATE_IDLE) scheduleViewport(runtime)
                }
                override fun onScrolled(recyclerView: RecyclerView, dx: Int, dy: Int) {
                    scrollDirection = if (isHorizontal) dx else dy
                    scheduleViewport(runtime)
                }
            })
        } else super.makeView(context, runtime, imageLoader)

    override fun updateComponent(runtime: TXTemplateEngine) {
        if (isVirtual) {
            (view as? RecyclerView)?.let {
                val enabled = node.typed.listProperties.scrollBarEnable
                it.isHorizontalScrollBarEnabled = enabled && isHorizontal
                it.isVerticalScrollBarEnabled = enabled && !isHorizontal
            }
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
                else {
                    val changed = newlyAvailable + resized
                    recycler.post {
                        if (recycler.adapter !== adapter || runtime.isClosed) return@post
                        // A retained root can be removed/reinserted by a window reorder even
                        // when availability and size are unchanged. Repair every empty attached
                        // holder after the complete batch, not just newly created components.
                        for (index in 0 until recycler.childCount) {
                            val holder = recycler.getChildViewHolder(recycler.getChildAt(index)) as? CellHolder ?: continue
                            val position = holder.bindingAdapterPosition
                            if (position in items.indices && (itemId(position) in changed || holder.container.childCount == 0))
                                adapter.onBindViewHolder(holder, position)
                        }
                        for (id in changed) {
                            val position = itemPositions[id] ?: continue
                            if (id in node.children && recycler.findViewHolderForAdapterPosition(position) == null)
                                adapter.notifyItemChanged(position)
                        }
                        scheduleViewport(runtime)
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
                last < requestedFirst + requestedCount - (if (movement > 0) 4 else 0)) {
                pendingWindow = null
                return
            }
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
                        if (recycler.adapter === this && pending != null) {
                            // A reversal/layout may have changed the viewport since scheduling.
                            val manager = recycler.layoutManager as? LinearLayoutManager ?: return@postOnAnimation
                            val firstVisible = manager.findFirstVisibleItemPosition()
                            val lastVisible = manager.findLastVisibleItemPosition()
                            if (firstVisible >= 0 && lastVisible >= 0) {
                                val count = minOf(32, maxOf(16, lastVisible - firstVisible + 9))
                                val first = maxOf(0, if (scrollDirection >= 0) firstVisible - 2 else lastVisible - count + 3)
                                applyWindow(first, count)
                            }
                        }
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
            val layout = holder.itemView.layoutParams as? RecyclerView.LayoutParams
                ?: RecyclerView.LayoutParams(itemWidth, height)
            layout.width = itemWidth
            layout.height = height
            holder.itemView.layoutParams = layout
            if (alreadyBound) {
                holder.container.getChildAt(0).layoutParams = FrameLayout.LayoutParams(itemWidth, height)
                return
            }
            cellView?.invoke(id)?.let { content ->
                if (content.parent !== holder.container && content.isAttachedToWindow) return
                (content.parent as? ViewGroup)?.removeView(content)
                holder.container.addView(content, FrameLayout.LayoutParams(itemWidth, height))
            }
        }
        override fun onViewAttachedToWindow(holder: CellHolder) {
            val position = holder.bindingAdapterPosition
            if (position in items.indices && holder.container.childCount == 0) onBindViewHolder(holder, position)
            // Cached estimates can enter the viewport without another onBind callback.
            // onScrolled supplies the current visible range after layout completes.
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
