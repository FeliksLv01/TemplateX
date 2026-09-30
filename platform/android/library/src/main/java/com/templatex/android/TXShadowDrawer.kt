// Copyright 2023 The Lynx Authors. All rights reserved.
// Licensed under the Apache License, Version 2.0.
// Adapted from UIShadowProxy.ShadowDrawer at Lynx commit 60e55bc.
package com.templatex.android

import android.graphics.Canvas
import android.graphics.Color
import android.graphics.LinearGradient
import android.graphics.Matrix
import android.graphics.Paint
import android.graphics.Path
import android.graphics.RadialGradient
import android.graphics.Rect
import android.graphics.RectF
import android.graphics.Region
import android.graphics.Shader
import android.os.Build
import android.util.Log
import kotlin.math.max
import kotlin.math.min

internal class TXShadowDrawer {
    class ShadowData {
        var color = 0
        var offsetX = 0f
        var offsetY = 0f
        var blurRadius = 0f
        var spreadRadius = 0f
        var blurRenderRadiusExtent = 0f
        var inset = false
    }

    private val paint = Paint(Paint.ANTI_ALIAS_FLAG or Paint.DITHER_FLAG)
    private val cornerShadowPaintLT = Paint(Paint.ANTI_ALIAS_FLAG or Paint.DITHER_FLAG).apply {
        style = Paint.Style.FILL
        isDither = true
    }
    private val cornerShadowPaintRT = Paint(cornerShadowPaintLT)
    private val cornerShadowPaintLB = Paint(cornerShadowPaintLT)
    private val cornerShadowPaintRB = Paint(cornerShadowPaintLT)
    private val edgeShadowPaint = Paint(cornerShadowPaintLT)
    private val childBounds = RectF()
    private val childOrigBounds = RectF()
    private val cornerRadiusArray = FloatArray(8)
    private val cornerOrigRadiusArray = FloatArray(8)
    private var boxShadow: ShadowData? = null
    private val boxPath = Path()
    private val origBoxPath = Path()
    private val cornerPathLT = Path()
    private val cornerPathRB = Path()
    private val cornerPathLB = Path()
    private val cornerPathRT = Path()
    private val edgePathTop = Path()
    private val edgePathBottom = Path()
    private val edgePathLeft = Path()
    private val edgePathRight = Path()
    private var clipShadowPath = false

    fun updateShadow(shadow: ShadowData?, bounds: Rect, radii: FloatArray?) {
        boxShadow = shadow
        if (radii != null && radii.size == 8) {
            radii.copyInto(cornerOrigRadiusArray)
        } else {
            cornerOrigRadiusArray.fill(0f)
        }
        cornerOrigRadiusArray.copyInto(cornerRadiusArray)
        childBounds.set(bounds)
        childOrigBounds.set(bounds)
        if (shadow == null) return

        var inset = (shadow.spreadRadius - shadow.blurRadius / 2) * (if (shadow.inset) 1 else -1)
        if (inset > 0) {
            inset = min(inset, min(childBounds.width(), childBounds.height()) / 2)
        }
        childBounds.inset(inset, inset)
        childBounds.offset(shadow.offsetX, shadow.offsetY)
        for (i in cornerRadiusArray.indices) {
            cornerRadiusArray[i] = max(cornerRadiusArray[i] - inset, 0f)
        }
        adjustBorderRadiusForBound(childBounds, cornerRadiusArray)

        buildShadowCorner(cornerPathLT, cornerRadiusArray[0], cornerRadiusArray[1], shadow)
        buildShadowCorner(cornerPathRT, cornerRadiusArray[2], cornerRadiusArray[3], shadow)
        buildShadowCorner(cornerPathRB, cornerRadiusArray[4], cornerRadiusArray[5], shadow)
        buildShadowCorner(cornerPathLB, cornerRadiusArray[6], cornerRadiusArray[7], shadow)
        buildShadowPaint(shadow)
        buildShadowPath(shadow)
    }

    private fun adjustBorderRadiusForBound(rect: RectF, radii: FloatArray) {
        if (rect.width() == 0f || rect.height() == 0f) return
        var scale = 1f
        if (radii[0] + radii[2] > rect.width()) scale = min(scale, rect.width() / (radii[0] + radii[2]))
        if (radii[4] + radii[6] > rect.width()) scale = min(scale, rect.width() / (radii[4] + radii[6]))
        if (radii[1] + radii[7] > rect.height()) scale = min(scale, rect.height() / (radii[1] + radii[7]))
        if (radii[3] + radii[5] > rect.height()) scale = min(scale, rect.height() / (radii[3] + radii[5]))
        if (scale < 1f) {
            for (i in radii.indices) radii[i] *= scale
        }
    }

    private fun buildShadowPath(shadow: ShadowData) {
        val pathDiffTop = Path()
        val pathDiffBottom = Path()
        val pathDiffLeft = Path()
        val pathDiffRight = Path()

        boxPath.reset()
        origBoxPath.reset()
        boxPath.addRoundRect(childBounds, cornerRadiusArray, Path.Direction.CW)
        origBoxPath.addRoundRect(childOrigBounds, cornerOrigRadiusArray, Path.Direction.CW)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            boxPath.op(origBoxPath, if (shadow.inset) Path.Op.REVERSE_DIFFERENCE else Path.Op.DIFFERENCE)
        } else {
            clipShadowPath = true
            boxPath.addRoundRect(childOrigBounds, cornerOrigRadiusArray, Path.Direction.CCW)
        }
        paint.color = shadow.color

        pathDiffTop.set(origBoxPath)
        pathDiffTop.offset(-childBounds.left, -childBounds.top)
        val matrix = Matrix()
        matrix.preRotate(-180f)
        matrix.preTranslate(-childBounds.right, -childBounds.bottom)
        pathDiffBottom.set(origBoxPath)
        pathDiffBottom.transform(matrix)
        matrix.reset()
        matrix.preRotate(-270f)
        matrix.preTranslate(-childBounds.left, -childBounds.bottom)
        pathDiffLeft.set(origBoxPath)
        pathDiffLeft.transform(matrix)
        matrix.reset()
        matrix.preRotate(-90f)
        matrix.preTranslate(-childBounds.right, -childBounds.top)
        pathDiffRight.set(origBoxPath)
        pathDiffRight.transform(matrix)

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.KITKAT) {
            val pathOp = if (shadow.inset) Path.Op.INTERSECT else Path.Op.DIFFERENCE
            if (!cornerPathLT.isEmpty) cornerPathLT.op(pathDiffTop, pathOp)
            if (!cornerPathRB.isEmpty) cornerPathRB.op(pathDiffBottom, pathOp)
            if (!cornerPathLB.isEmpty) cornerPathLB.op(pathDiffLeft, pathOp)
            if (!cornerPathRT.isEmpty) cornerPathRT.op(pathDiffRight, pathOp)
        }

        edgePathTop.reset()
        edgePathBottom.reset()
        edgePathLeft.reset()
        edgePathRight.reset()
        val startY = if (shadow.inset) 0f else -shadow.blurRenderRadiusExtent
        val endY = if (shadow.inset) shadow.blurRenderRadiusExtent else 0f
        edgePathTop.addRect(cornerRadiusArray[0], startY, childBounds.width() - cornerRadiusArray[2], endY, Path.Direction.CW)
        edgePathBottom.addRect(cornerRadiusArray[4], startY, childBounds.width() - cornerRadiusArray[6], endY, Path.Direction.CW)
        edgePathLeft.addRect(cornerRadiusArray[7], startY, childBounds.height() - cornerRadiusArray[1], endY, Path.Direction.CW)
        edgePathRight.addRect(cornerRadiusArray[3], startY, childBounds.height() - cornerRadiusArray[5], endY, Path.Direction.CW)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.KITKAT) {
            val pathOp = if (shadow.inset) Path.Op.INTERSECT else Path.Op.DIFFERENCE
            if (!edgePathTop.isEmpty) edgePathTop.op(pathDiffTop, pathOp)
            if (!edgePathBottom.isEmpty) edgePathBottom.op(pathDiffBottom, pathOp)
            if (!edgePathLeft.isEmpty) edgePathLeft.op(pathDiffLeft, pathOp)
            if (!edgePathRight.isEmpty) edgePathRight.op(pathDiffRight, pathOp)
        }
    }

    private fun buildShadowCorner(path: Path, radiusX: Float, radiusY: Float, shadow: ShadowData) {
        path.reset()
        var inset = if (shadow.inset) shadow.blurRenderRadiusExtent else -shadow.blurRenderRadiusExtent
        val innerBounds = RectF(0f, 0f, 2 * radiusX, 2 * radiusY)
        val outerBounds = RectF(innerBounds)
        if (inset > 0) inset = min(inset, min(outerBounds.width(), outerBounds.height()) / 2)
        if (inset > -0.1f && inset < 0.1f) return
        outerBounds.inset(inset, inset)
        path.fillType = Path.FillType.EVEN_ODD
        path.moveTo(0f, radiusY)
        path.rLineTo(inset, 0f)
        path.arcTo(outerBounds, 180f, 90f, false)
        path.arcTo(innerBounds, 270f, -90f, false)
        path.close()
    }

    private fun buildShadowPaint(shadow: ShadowData) {
        val alpha = Color.alpha(shadow.color)
        val red = Color.red(shadow.color)
        val green = Color.green(shadow.color)
        val blue = Color.blue(shadow.color)
        paint.color = shadow.color
        val colors = IntArray(multiplier.size) { index ->
            Color.argb((alpha * multiplier[index]).toInt(), red, green, blue)
        }
        edgeShadowPaint.shader = LinearGradient(
            0f, 0f, 0f, if (shadow.inset) shadow.blurRenderRadiusExtent else -shadow.blurRenderRadiusExtent,
            colors, null, Shader.TileMode.CLAMP
        )
        buildCornerShadowPaint(cornerShadowPaintLT, shadow, cornerRadiusArray[0], cornerRadiusArray[1])
        buildCornerShadowPaint(cornerShadowPaintRT, shadow, cornerRadiusArray[2], cornerRadiusArray[3])
        buildCornerShadowPaint(cornerShadowPaintRB, shadow, cornerRadiusArray[4], cornerRadiusArray[5])
        buildCornerShadowPaint(cornerShadowPaintLB, shadow, cornerRadiusArray[6], cornerRadiusArray[7])
    }

    private fun buildCornerShadowPaint(paint: Paint, shadow: ShadowData, radiusX: Float, radiusY: Float) {
        val shadowSize = shadow.blurRenderRadiusExtent
        val radius = (radiusX + radiusY) / 2
        val alpha = Color.alpha(shadow.color)
        val red = Color.red(shadow.color)
        val green = Color.green(shadow.color)
        val blue = Color.blue(shadow.color)
        val count = multiplier.size
        if (shadow.inset) {
            if (radius <= 1e-6f) {
                paint.shader = null
                return
            }
            val endRatio = shadowSize / radius
            val factors = FloatArray(count + 1)
            val colors = IntArray(count + 1)
            factors[count] = 1f
            colors[count] = shadow.color
            for (i in 1 until count) {
                factors[count - i] = max(1f - endRatio * i / (count - 1), 0f)
                colors[count - i] = Color.argb((alpha * multiplier[i]).toInt(), red, green, blue)
            }
            factors[0] = 0f
            colors[0] = Color.argb(0, red, green, blue)
            paint.shader = RadialGradient(radiusX, radiusY, radius, colors, factors, Shader.TileMode.CLAMP)
        } else {
            if (radius + shadowSize <= 1e-6f) {
                paint.shader = null
                return
            }
            val startRatio = radius / (radius + shadowSize)
            val factors = FloatArray(count + 1)
            val colors = IntArray(count + 1)
            factors[0] = 0f
            factors[1] = startRatio
            colors[0] = shadow.color
            colors[1] = shadow.color
            for (i in 2..count) {
                factors[i] = startRatio + (1f - startRatio) * (i - 1) / (count - 1)
                colors[i] = Color.argb((alpha * multiplier[i - 1]).toInt(), red, green, blue)
            }
            paint.shader = RadialGradient(radiusX, radiusY, radius + shadowSize, colors, factors, Shader.TileMode.CLAMP)
        }
    }

    fun draw(canvas: Canvas) {
        val shadow = boxShadow ?: return
        val saved = canvas.save()
        if (clipShadowPath) {
            canvas.clipPath(origBoxPath, if (shadow.inset) Region.Op.INTERSECT else Region.Op.DIFFERENCE)
        }
        canvas.drawPath(boxPath, paint)
        try {
            drawShadow(canvas)
        } catch (error: Exception) {
            Log.e("TemplateXCardShadow", "Exception occurred while drawing shadow", error)
        } finally {
            canvas.restoreToCount(saved)
        }
    }

    private fun drawShadow(canvas: Canvas) {
        var saved = canvas.save()
        canvas.translate(childBounds.left, childBounds.top)
        canvas.drawPath(cornerPathLT, cornerShadowPaintLT)
        canvas.drawPath(edgePathTop, edgeShadowPaint)
        canvas.restoreToCount(saved)

        saved = canvas.save()
        canvas.translate(childBounds.right, childBounds.bottom)
        canvas.rotate(180f)
        canvas.drawPath(cornerPathRB, cornerShadowPaintRB)
        canvas.drawPath(edgePathBottom, edgeShadowPaint)
        canvas.restoreToCount(saved)

        saved = canvas.save()
        canvas.translate(childBounds.left, childBounds.bottom)
        canvas.rotate(270f)
        canvas.drawPath(cornerPathLB, cornerShadowPaintLB)
        canvas.drawPath(edgePathLeft, edgeShadowPaint)
        canvas.restoreToCount(saved)

        saved = canvas.save()
        canvas.translate(childBounds.right, childBounds.top)
        canvas.rotate(90f)
        canvas.drawPath(cornerPathRT, cornerShadowPaintRT)
        canvas.drawPath(edgePathRight, edgeShadowPaint)
        canvas.restoreToCount(saved)
    }

    companion object {
        // pow(3, -2*x), x = 0.0, 0.1, ..., 0.9; approximates Gaussian blur opacity.
        private val multiplier = doubleArrayOf(
            1.0, 0.8027415617602307, 0.6443940149772542, 0.5172818579717866,
            0.41524364653850576, 0.3333333333333333, 0.2075805205867436,
            0.1147980049924181, 0.0424272859905955, 0.0
        )
    }
}
