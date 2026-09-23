# Private Yoga dependency

`tools/sync_deps.py` downloads and verifies Yoga 3.2.1. During sync it also generates `templatex_yoga_prefix.h`: every `YG*` identifier receives a `TemplateX` prefix, the `yoga` namespace under `facebook::yoga` is renamed, and Yoga's own export attributes are hidden. CMake injects this single define file into private Yoga translation units with `-include`. Upstream Yoga source remains unchanged, avoiding static-symbol collisions with a host's Yoga copy.

TemplateX public headers must not expose Yoga types. Only the layout adapter may include the private Yoga header.

TemplateX pins Yoga 3.2.1. Source is not committed to this workspace; download and verify its SHA-256 with:

```sh
python3 tools/sync_deps.py
```

`source/` is generated and must not be edited manually. A version upgrade must update the sync script, shared layout cases, and all four platform build configurations together.
