import { A2UIDemoSurface } from '../../../platform/web/a2ui_demo_surface';

export function verifyStyledCatalog() {
  const surface = new A2UIDemoSurface();
  surface.apply({
    version: 'v0.9.1',
    createSurface: { surfaceId: 'styled', catalogId: 'urn:templatex:a2ui:catalog:styled:v1' },
  });
  const result = surface.apply({
    version: 'v0.9.1',
    updateComponents: {
      surfaceId: 'styled',
      components: [
        { id: 'root', component: 'Card', child: 'body', backgroundColor: '#245D4C' },
        { id: 'body', component: 'Column', children: ['inner'] },
        { id: 'inner', component: 'Card', child: 'text' },
        { id: 'text', component: 'Text', text: 'Color', color: '#FFFFFF' },
      ],
    },
  });
  const root = (result.templateInput as { template: { root: any } }).template.root;
  let invalid = false;
  try {
    surface.apply({
      version: 'v0.9.1',
      updateComponents: {
        surfaceId: 'styled',
        components: [{ id: 'text', component: 'Text', text: 'No', color: 'red' }],
      },
    });
  } catch {
    invalid = true;
  }
  const basic = new A2UIDemoSurface();
  basic.apply({
    version: 'v0.9.1',
    createSurface: {
      surfaceId: 'basic',
      catalogId: 'https://a2ui.org/specification/v0_9_1/catalogs/basic/catalog.json',
    },
  });
  let basicRejects = false;
  try {
    basic.apply({
      version: 'v0.9.1',
      updateComponents: {
        surfaceId: 'basic',
        components: [{ id: 'root', component: 'Text', text: 'No', color: '#FFFFFF' }],
      },
    });
  } catch {
    basicRejects = true;
  }
  return {
    root: root.style,
    body: root.children[0].style,
    inner: root.children[0].children[0].style,
    text: root.children[0].children[0].children[0].style,
    invalid,
    basicRejects,
  };
}
