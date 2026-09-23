package com.templatex.android

import android.content.Context
import android.view.View
import org.json.JSONObject

class NativeComponentRegistry(private val runtime: Runtime) {
    interface Factory {
        fun create(context: Context, node: JSONObject): View
        fun update(view: View, node: JSONObject)
    }

    private val factories = mutableMapOf<String, Factory>()

    fun register(manifest: String, factory: Factory) {
        val name = JSONObject(manifest).getString("name")
        require(name.isNotEmpty() && name !in factories) { "Invalid or duplicate custom component name" }
        factories[name] = factory
        runtime.registerComponent(manifest)
    }

    fun supports(type: String): Boolean = factories.containsKey(type)
    fun create(context: Context, node: JSONObject): View? = factories[node.getString("type")]?.create(context, node)
    fun update(view: View, node: JSONObject) { factories[node.getString("type")]?.update(view, node) }
}
