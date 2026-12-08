"""Load the example binaries with synthetic host data through the public C API."""
import ctypes as c
import json
import sys
from pathlib import Path

host = Path(__file__).resolve().parents[2] / "out/cmake/host"
candidates = [host / "lib/libTemplateX.dylib", host / "lib/libTemplateX.so", host / "bin/TemplateX.dll"]
library = next((path for path in candidates if path.exists()), None)
if library is None:
    raise SystemExit("Build the host shared library with cmake --build --preset host")
api = c.CDLL(str(library))
api.TemplateXEngineCreate.restype = c.c_void_p
api.TemplateXEngineDestroy.argtypes = [c.c_void_p]
api.TemplateXLoadBinary.argtypes = [c.c_void_p, c.c_char_p, c.c_size_t, c.c_char_p]
api.TemplateXUpdateTheme.argtypes = [c.c_void_p, c.c_char_p]
api.TemplateXSetListWindow.argtypes = [c.c_void_p, c.c_char_p, c.c_size_t, c.c_size_t]
for call in (api.TemplateXLoadBinary, api.TemplateXUpdateTheme, api.TemplateXSetListWindow):
    call.restype = c.c_char_p

cases = {
    "card": {"title": "Field notebook", "price": "12.50", "level": 3},
    "typed-list": {"rows": [{"key": "a", "id": "a", "type": "title", "title": "Field notebook"}]},
    "nested-events": {"draft": "First entry"},
}
for name, data in cases.items():
    binary = (Path(sys.argv[1]) / (name + ".txb")).read_bytes()
    engine = api.TemplateXEngineCreate()
    try:
        assert engine
        theme = api.TemplateXUpdateTheme(engine, b'{"color":{"textTitle":"#112233"},"font":{}}')
        assert json.loads(theme) == {}, theme
        result = api.TemplateXLoadBinary(engine, binary, len(binary), json.dumps(data).encode())
        assert json.loads(result) == {}, (name, result)
        if name == "typed-list":
            window = api.TemplateXSetListWindow(engine, b"directory", 0, 1)
            assert json.loads(window) == {}, window
    finally:
        api.TemplateXEngineDestroy(engine)
