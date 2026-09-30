# Lynx border and radius comparison

This page recreates the TemplateX Android border sample shown by `examples/shared/border-radius.json`. The header and footer mirror the Android demo so that screenshots are easy to compare; the border sample itself uses the same sizes, colors, side styles, and corner radii. The header buttons are visual placeholders.

```sh
cd TemplateX/examples/lynx-comparison
pnpm install --frozen-lockfile
pnpm dev
```

Open the `main.lynx.bundle` URL printed by Rspeedy in Lynx Explorer. For a fixed build, run `pnpm build`; the bundle is written to `dist/main.lynx.bundle`.

Compare the outer View's four differently colored sides and elliptical corners, the Text's four independent corner pairs, the Image's white border and clipping, and the yellow View's groove/ridge/inset/outset sides. Use screenshots from the same device and viewport for a pixel comparison; different host navigation bars and system fonts affect the full-page image.
