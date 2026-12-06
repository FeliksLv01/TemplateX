# Private Yoga dependency

`tools/sync_deps.py` downloads and verifies Yoga commit `403c3632a198eac10694c6ec6ba6676fb43dcb76`. It scans the pinned sources to generate `templatex_yoga_prefix.h`, which prefixes non-macro `YG*` identifiers with `TemplateX`, renames `facebook::yoga` to `facebook::templatex_yoga`, and hides Yoga exports. CMake injects this single define file into private Yoga translation units with `-include`. Upstream Yoga source remains unchanged, avoiding static-symbol collisions with a host's Yoga copy.

TemplateX public headers must not expose Yoga types. Only the layout adapter may include the private Yoga header.

To upgrade an existing checkout, move the old generated `source/` directory aside. Download and verify the pinned archive with the sync script.

```sh
python3 tools/sync_deps.py
```

`source/` is generated and must not be edited manually. A version upgrade must update the sync script, shared layout cases, and all four platform build configurations together.
