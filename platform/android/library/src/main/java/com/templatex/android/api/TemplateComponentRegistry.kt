package com.templatex.android

import android.content.Context
import android.view.View
import android.view.ViewGroup
import org.json.JSONObject

class TemplateComponentRegistry(private val runtime: TemplateEngine? = null) {
    interface Factory {
        fun create(context: Context, node: JSONObject): View
        fun update(view: View, node: JSONObject)

        fun update(
            view: View,
            node: JSONObject,
            changedProps: Set<String>,
            emitEvent: (String, JSONObject) -> Unit,
        ) {
            update(view, node)
        }

        fun destroy(view: View) {}

        fun childContainer(view: View): ViewGroup? = view as? ViewGroup
    }

    interface CatalogFactory {
        fun create(context: Context, props: CatalogProps): View
        fun update(view: View, props: CatalogProps)
    }

    private val factories = mutableMapOf<String, Factory>()
    private val catalogFactories = mutableMapOf<String, CatalogFactory>()
    private val manifests = linkedMapOf<String, String>()

    fun register(manifest: String, factory: Factory) {
        val name = JSONObject(manifest).getString("name")
        require(name.isNotEmpty() && name !in factories) { "Invalid or duplicate custom component name" }
        factories[name] = factory
        manifests[name] = manifest
        runtime?.registerComponent(manifest)
    }

    fun registerCatalog(name: String, factory: Factory) {
        val manifest = GeneratedCatalogManifest.value(name)
            ?: error("Unknown catalog platform component: $name")
        register(manifest, factory)
    }

    fun registerCatalog(name: String, factory: CatalogFactory) {
        val manifest = GeneratedCatalogManifest.value(name)
            ?: error("Unknown catalog platform component: $name")
        require(name !in catalogFactories && name !in factories) { "Duplicate catalog platform component: $name" }
        manifests[name] = manifest
        runtime?.registerComponent(manifest)
        catalogFactories[name] = factory
    }

    internal fun installInto(target: TemplateComponentRegistry) {
        for ((name, manifest) in manifests) {
            if (target.supports(name)) continue
            val catalogFactory = catalogFactories[name]
            if (catalogFactory != null) {
                target.registerCatalog(name, catalogFactory)
            } else {
                factories[name]?.let { target.register(manifest, it) }
            }
        }
    }

    fun supports(type: String): Boolean = factories.containsKey(type) || catalogFactories.containsKey(type)
    fun create(context: Context, node: JSONObject): View? = factories[node.getString("type")]?.create(context, node)
    fun update(view: View, node: JSONObject) { factories[node.getString("type")]?.update(view, node) }

    internal fun create(context: Context, node: RenderNode): View? {
        val props = txCatalogProps(node.type, node.typed)
        return if (props != null) catalogFactories[node.type]?.create(context, props)
            ?: factories[node.type]?.create(context, node.componentInput())
        else create(context, node.componentInput())
    }

    internal fun update(
        view: View,
        node: RenderNode,
        changedProps: Set<String> = emptySet(),
        emitEvent: (String, JSONObject) -> Unit = { _, _ -> },
    ) {
        val props = txCatalogProps(node.type, node.typed)
        if (props != null && catalogFactories[node.type] != null) {
            catalogFactories.getValue(node.type).update(view, props)
        } else {
            factories[node.type]?.update(view, node.componentInput(), changedProps, emitEvent)
        }
    }

    internal fun destroy(view: View, type: String) {
        factories[type]?.destroy(view)
    }

    internal fun childContainer(view: View, type: String): ViewGroup? =
        factories[type]?.childContainer(view) ?: (view as? ViewGroup)
}
