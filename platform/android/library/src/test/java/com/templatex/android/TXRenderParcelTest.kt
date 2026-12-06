package com.templatex.android

import java.nio.ByteBuffer
import java.nio.ByteOrder
import org.json.JSONObject
import org.junit.Assert.*
import org.junit.Test

class TXRenderParcelTest {
    @Test fun preservesOperationOrderAndNestedValues() {
        val wire = ByteBuffer.allocateDirect(512).order(ByteOrder.LITTLE_ENDIAN)
        fun tag(value: Int) { wire.put(value.toByte()) }
        fun text(value: String) {
            val bytes = value.toByteArray()
            wire.putInt(bytes.size).put(bytes)
        }
        fun property(name: String) { tag(1); text("root"); tag(0); text(name) }
        tag(0); text("root"); text("View")
        property("custom"); tag(6); wire.putInt(1); text("标题")
        tag(5); wire.putInt(5); tag(0); tag(1); tag(2); tag(3); wire.putDouble(1.25); tag(4); text("🪴")
        property("clear"); tag(7)
        tag(2); text("root"); text("handle")
        tag(3); text("root"); text("child"); wire.putInt(3)
        tag(4); text("root"); text("child")
        tag(5); text("child")
        tag(6); text("root")
        tag(7); text("root"); listOf(-1f, 2f, 3.5f, 4f).forEach(wire::putFloat)
        tag(8); wire.putFloat(3.5f).putFloat(4f)
        wire.flip()
        val ops = TXRenderParcel(wire).toJSONArray()
        assertEquals(0, wire.position())
        assertEquals(listOf("create", "property", "property", "event", "insert", "remove", "delete", "root", "layout", "size"),
            (0 until ops.length()).map { ops.getJSONObject(it).getString("op") })
        val items = ops.getJSONObject(1).getJSONObject("value").getJSONArray("标题")
        assertSame(JSONObject.NULL, items[0]); assertEquals(false, items[1]); assertEquals(true, items[2])
        assertEquals(1.25, items[3]); assertEquals("🪴", items[4])
        assertTrue(ops.getJSONObject(2).getBoolean("remove"))
        assertEquals(3, ops.getJSONObject(4).getInt("index"))
        assertEquals(-1.0, ops.getJSONObject(8).getDouble("x"), 0.0)
        assertEquals(4.0, ops.getJSONObject(9).getDouble("height"), 0.0)
    }

    @Test(expected = IllegalArgumentException::class)
    fun rejectsTruncatedStringBeforeAllocating() {
        val wire = ByteBuffer.allocate(5).order(ByteOrder.LITTLE_ENDIAN)
        wire.put(0).putInt(Int.MAX_VALUE).flip()
        TXRenderParcel(wire).toJSONArray()
    }
}
