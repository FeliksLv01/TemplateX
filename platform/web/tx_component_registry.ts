import { generatedPlatformManifest } from './generated_components';
export class TXComponentRegistry<Renderer> {
  private readonly renderers = new Map<string, Renderer>();
  private readonly manifests = new Map<string, { name: string; props: Record<string, string>; children?: boolean }>();
  register(
    engine: {
      registerComponent: (manifest: { name: string; props: Record<string, string>; children?: boolean }) => void;
    },
    manifest: { name: string; props: Record<string, string>; children?: boolean },
    renderer: Renderer,
  ) {
    if (!manifest.name || this.renderers.has(manifest.name))
      throw new Error('Invalid or duplicate custom component name');
    engine.registerComponent(manifest);
    this.renderers.set(manifest.name, renderer);
    this.manifests.set(manifest.name, structuredClone(manifest));
  }
  registerCatalog(
    engine: {
      registerComponent: (manifest: { name: string; props: Record<string, string>; children?: boolean }) => void;
    },
    name: string,
    renderer: Renderer,
  ) {
    const manifest = generatedPlatformManifest(name);
    if (!manifest) throw new Error(`Unknown catalog platform component: ${name}`);
    this.register(engine, manifest, renderer);
  }
  fork(engine: {
    registerComponent: (manifest: { name: string; props: Record<string, string>; children?: boolean }) => void;
  }): TXComponentRegistry<Renderer> {
    const registry = new TXComponentRegistry<Renderer>();
    for (const [name, manifest] of this.manifests)
      registry.register(engine, structuredClone(manifest), this.renderers.get(name)!);
    return registry;
  }
  get(type: string): Renderer | undefined {
    return this.renderers.get(type);
  }
}
