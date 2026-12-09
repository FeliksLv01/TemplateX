package com.templatex.android

import java.nio.ByteBuffer
import java.nio.ByteOrder
import org.json.JSONArray
import org.json.JSONObject

private enum class Op(val wireName: String, val tag: Int) {
    CREATE("create", 0),
    PROPERTY("property", 1),
    EVENT("event", 2),
    INSERT("insert", 3),
    REMOVE("remove", 4),
    DELETE("delete", 5),
    ROOT("root", 6),
    LAYOUT("layout", 7),
    SIZE("size", 8);

    companion object {
        private val byName = entries.associateBy { it.wireName }
        private val byTag = entries.associateBy { it.tag }
        fun decode(name: String) = byName[name] ?: error("Unknown render operation")
        fun decode(tag: Int) = byTag[tag] ?: error("Unknown render opcode")
    }
}

internal enum class RenderDomain(val wireName: String) {
    PROPS("props"), STYLE("style");

    companion object {
        private val byName = entries.associateBy { it.wireName }
        fun decode(name: String) = byName[name] ?: error("Unknown property domain")
    }
}

internal interface MutationConsumer {
    fun create(id: String, type: String)
    fun property(id: String, domain: RenderDomain, name: String, value: Any?)
    fun event(id: String, handle: String)
    fun insert(parentID: String, childID: String, index: Int)
    fun remove(parentID: String, childID: String)
    fun delete(id: String)
    fun root(id: String)
    fun layout(id: String, x: Double, y: Double, width: Double, height: Double)
    fun size(width: Double, height: Double)
}

internal fun JSONArray.visit(sink: MutationConsumer) {
    for (i in 0 until length()) {
        val op = getJSONObject(i)
        when (Op.decode(op.getString("op"))) {
            Op.CREATE -> sink.create(op.getString("id"), op.getString("type"))
            Op.PROPERTY -> sink.property(op.getString("id"), RenderDomain.decode(op.getString("domain")), op.getString("name"), if (op.getBoolean("remove")) null else op.get("value"))
            Op.EVENT -> sink.event(op.getString("id"), op.getString("handle"))
            Op.INSERT -> sink.insert(op.getString("parent"), op.getString("child"), op.getInt("index"))
            Op.REMOVE -> sink.remove(op.getString("parent"), op.getString("child"))
            Op.DELETE -> sink.delete(op.getString("id"))
            Op.ROOT -> sink.root(op.getString("id"))
            Op.LAYOUT -> sink.layout(op.getString("id"), op.getDouble("x"), op.getDouble("y"), op.getDouble("width"), op.getDouble("height"))
            Op.SIZE -> sink.size(op.getDouble("width"), op.getDouble("height"))
        }
    }
}

internal class RenderParcel(source: ByteBuffer) {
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

    fun visit(sink: MutationConsumer) {
        while (buffer.hasRemaining()) when (Op.decode(tag())) {
            Op.CREATE -> sink.create(text(), text())
            Op.PROPERTY -> {
                val id = text()
                val domain = when (tag()) { 0 -> RenderDomain.PROPS; 1 -> RenderDomain.STYLE; else -> error("Unknown domain") }
                val name = text()
                val kind = tag()
                sink.property(id, domain, name, if (kind == 7) null else field(kind))
            }
            Op.EVENT -> sink.event(text(), text())
            Op.INSERT -> sink.insert(text(), text(), count())
            Op.REMOVE -> sink.remove(text(), text())
            Op.DELETE -> sink.delete(text())
            Op.ROOT -> sink.root(text())
            Op.LAYOUT -> sink.layout(text(), scalar(), scalar(), scalar(), scalar())
            Op.SIZE -> sink.size(scalar(), scalar())
        }
    }

    fun toJSONArray(): JSONArray {
        val result = JSONArray()
        visit(object : MutationConsumer {
            fun record(op: Op) = JSONObject().put("op", op.wireName).also { result.put(it) }
            override fun create(id: String, type: String) {
                record(Op.CREATE).put("id", id).put("type", type)
            }
            override fun property(id: String, domain: RenderDomain, name: String, value: Any?) {
                record(Op.PROPERTY).put("id", id).put("domain", domain.wireName).put("name", name).put("remove", value == null).put("value", value)
            }
            override fun event(id: String, handle: String) {
                record(Op.EVENT).put("id", id).put("handle", handle)
            }
            override fun insert(parentID: String, childID: String, index: Int) {
                record(Op.INSERT).put("parent", parentID).put("child", childID).put("index", index)
            }
            override fun remove(parentID: String, childID: String) {
                record(Op.REMOVE).put("parent", parentID).put("child", childID)
            }
            override fun delete(id: String) {
                record(Op.DELETE).put("id", id)
            }
            override fun root(id: String) {
                record(Op.ROOT).put("id", id)
            }
            override fun layout(id: String, x: Double, y: Double, width: Double, height: Double) {
                record(Op.LAYOUT).put("id", id).put("x", x).put("y", y).put("width", width).put("height", height)
            }
            override fun size(width: Double, height: Double) {
                record(Op.SIZE).put("width", width).put("height", height)
            }
        })
        return result
    }
}
