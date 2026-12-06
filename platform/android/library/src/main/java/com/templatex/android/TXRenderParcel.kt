package com.templatex.android

import java.nio.ByteBuffer
import java.nio.ByteOrder
import org.json.JSONArray
import org.json.JSONObject

internal interface TXMutationConsumer {
    fun create(id: String, type: String)
    fun property(id: String, domain: String, name: String, value: Any?)
    fun event(id: String, handle: String)
    fun insert(parentID: String, childID: String, index: Int)
    fun remove(parentID: String, childID: String)
    fun delete(id: String)
    fun root(id: String)
    fun layout(id: String, x: Double, y: Double, width: Double, height: Double)
    fun size(width: Double, height: Double)
}

internal fun JSONArray.visit(sink: TXMutationConsumer) {
    for (i in 0 until length()) {
        val op = getJSONObject(i)
        when (op.getString("op")) {
            "create" -> sink.create(op.getString("id"), op.getString("type"))
            "property" -> sink.property(op.getString("id"), op.getString("domain"), op.getString("name"), if (op.getBoolean("remove")) null else op.get("value"))
            "event" -> sink.event(op.getString("id"), op.getString("handle"))
            "insert" -> sink.insert(op.getString("parent"), op.getString("child"), op.getInt("index"))
            "remove" -> sink.remove(op.getString("parent"), op.getString("child"))
            "delete" -> sink.delete(op.getString("id"))
            "root" -> sink.root(op.getString("id"))
            "layout" -> sink.layout(op.getString("id"), op.getDouble("x"), op.getDouble("y"), op.getDouble("width"), op.getDouble("height"))
            "size" -> sink.size(op.getDouble("width"), op.getDouble("height"))
            else -> error("Unknown render operation")
        }
    }
}

internal class TXRenderParcel(source: ByteBuffer) {
    private val buffer = source.duplicate().order(ByteOrder.LITTLE_ENDIAN)
    private fun tag() = buffer.get().toInt()
    private fun count() = buffer.int.also { require(it >= 0) }
    private fun text(): String {
        val size = count()
        require(size <= buffer.remaining())
        val bytes = ByteArray(size)
        buffer.get(bytes)
        return bytes.toString(Charsets.UTF_8)
    }
    private fun scalar() = buffer.float.toDouble()
    private fun field(kind: Int): Any = when (kind) {
        0 -> JSONObject.NULL
        1 -> false
        2 -> true
        3 -> buffer.double
        4 -> text()
        5 -> JSONArray().apply { repeat(count()) { put(field(tag())) } }
        6 -> JSONObject().apply { repeat(count()) { put(text(), field(tag())) } }
        else -> error("Unknown render property tag $kind")
    }

    fun visit(sink: TXMutationConsumer) {
        while (buffer.hasRemaining()) when (tag()) {
            0 -> sink.create(text(), text())
            1 -> {
                val id = text()
                val domain = when (tag()) { 0 -> "props"; 1 -> "style"; else -> error("Unknown domain") }
                val name = text()
                val kind = tag()
                sink.property(id, domain, name, if (kind == 7) null else field(kind))
            }
            2 -> sink.event(text(), text())
            3 -> sink.insert(text(), text(), count())
            4 -> sink.remove(text(), text())
            5 -> sink.delete(text())
            6 -> sink.root(text())
            7 -> sink.layout(text(), scalar(), scalar(), scalar(), scalar())
            8 -> sink.size(scalar(), scalar())
            else -> error("Unknown render opcode")
        }
    }

    fun toJSONArray(): JSONArray {
        val result = JSONArray()
        visit(object : TXMutationConsumer {
            fun record(name: String) = JSONObject().put("op", name).also { result.put(it) }
            override fun create(id: String, type: String) {
                record("create").put("id", id).put("type", type)
            }
            override fun property(id: String, domain: String, name: String, value: Any?) {
                record("property").put("id", id).put("domain", domain).put("name", name).put("remove", value == null).put("value", value)
            }
            override fun event(id: String, handle: String) {
                record("event").put("id", id).put("handle", handle)
            }
            override fun insert(parentID: String, childID: String, index: Int) {
                record("insert").put("parent", parentID).put("child", childID).put("index", index)
            }
            override fun remove(parentID: String, childID: String) {
                record("remove").put("parent", parentID).put("child", childID)
            }
            override fun delete(id: String) {
                record("delete").put("id", id)
            }
            override fun root(id: String) {
                record("root").put("id", id)
            }
            override fun layout(id: String, x: Double, y: Double, width: Double, height: Double) {
                record("layout").put("id", id).put("x", x).put("y", y).put("width", width).put("height", height)
            }
            override fun size(width: Double, height: Double) {
                record("size").put("width", width).put("height", height)
            }
        })
        return result
    }
}
