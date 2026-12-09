import { generatedPlatformManifest } from './generated_components';

export interface ComponentManifest {
  name: string;
  props: Record<string, string>;
  children?: boolean;
  events?: string[];
}

export class ComponentRegistry<Renderer> {
  private readonly renderers = new Map<string, Renderer>();
  private readonly manifests = new Map<string, ComponentManifest>();

  define(manifest: ComponentManifest, renderer: Renderer) {
    if (!manifest.name || this.renderers.has(manifest.name)) {
      throw new Error('Invalid or duplicate custom component name');
    }
    this.renderers.set(manifest.name, renderer);
    this.manifests.set(manifest.name, structuredClone(manifest));
  }

  register(
    engine: { registerComponent: (manifest: ComponentManifest) => void },
    manifest: ComponentManifest,
    renderer: Renderer,
  ) {
    if (!manifest.name || this.renderers.has(manifest.name)) {
      throw new Error('Invalid or duplicate custom component name');
    }
    engine.registerComponent(manifest);
    this.renderers.set(manifest.name, renderer);
    this.manifests.set(manifest.name, structuredClone(manifest));
  }

  registerCatalog(
    engine: { registerComponent: (manifest: ComponentManifest) => void },
    name: string,
    renderer: Renderer,
  ) {
    const manifest = generatedPlatformManifest(name);
    if (!manifest) throw new Error(`Unknown catalog platform component: ${name}`);
    this.register(engine, manifest, renderer);
  }

  fork(
    engine: { registerComponent: (manifest: ComponentManifest) => void },
    defaults?: ComponentRegistry<Renderer>,
  ): ComponentRegistry<Renderer> {
    const registry = new ComponentRegistry<Renderer>();
    if (defaults) {
      for (const [name, manifest] of defaults.manifests) {
        if (!this.manifests.has(name)) {
          registry.register(engine, structuredClone(manifest), defaults.renderers.get(name)!);
        }
      }
    }
    for (const [name, manifest] of this.manifests) {
      registry.register(engine, structuredClone(manifest), this.renderers.get(name)!);
    }
    return registry;
  }

  get(type: string): Renderer | undefined {
    return this.renderers.get(type);
  }

  isContainer(type: string): boolean {
    return !!this.manifests.get(type)?.children;
  }
}
