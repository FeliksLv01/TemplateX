package com.templatex.android

import android.content.Context
import android.view.View
import org.json.JSONObject

class TXNativeComponentRegistry(private val runtime: TXTemplateEngine) {
    interface Factory {
        fun create(context: Context, node: JSONObject): View
        fun update(view: View, node: JSONObject)
    }

    interface CatalogFactory {
        fun create(context: Context, props: TXCatalogProps): View
        fun update(view: View, props: TXCatalogProps)
    }

    private val factories = mutableMapOf<String, Factory>()
    private val catalogFactories = mutableMapOf<String, CatalogFactory>()

    fun register(manifest: String, factory: Factory) {
        val name = JSONObject(manifest).getString("name")
        require(name.isNotEmpty() && name !in factories) { "Invalid or duplicate custom component name" }
        factories[name] = factory
        runtime.registerComponent(manifest)
    }

    fun registerCatalog(name: String, factory: Factory) {
        val manifest = TXGeneratedCatalogManifest.value(name)
            ?: error("Unknown catalog platform component: $name")
        register(manifest, factory)
    }

    fun registerCatalog(name: String, factory: CatalogFactory) {
        val manifest = TXGeneratedCatalogManifest.value(name)
            ?: error("Unknown catalog platform component: $name")
        require(name !in catalogFactories && name !in factories) { "Duplicate catalog platform component: $name" }
        runtime.registerComponent(manifest)
        catalogFactories[name] = factory
    }

    fun supports(type: String): Boolean = factories.containsKey(type) || catalogFactories.containsKey(type)
    fun create(context: Context, node: JSONObject): View? = factories[node.getString("type")]?.create(context, node)
    fun update(view: View, node: JSONObject) { factories[node.getString("type")]?.update(view, node) }

    internal fun create(context: Context, node: TXRenderNode): View? {
        val props = txCatalogProps(node.type, node.typed)
        return if (props != null) catalogFactories[node.type]?.create(context, props)
            ?: factories[node.type]?.create(context, node.componentInput())
        else create(context, node.componentInput())
    }

    internal fun update(view: View, node: TXRenderNode) {
        val props = txCatalogProps(node.type, node.typed)
        if (props != null && catalogFactories[node.type] != null) {
            catalogFactories.getValue(node.type).update(view, props)
        } else update(view, node.componentInput())
    }
}
