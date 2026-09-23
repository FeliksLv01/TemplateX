import ctypes
import json
import math
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
lib = ctypes.CDLL(sys.argv[1] if len(sys.argv) > 1 else str(root / "out/cmake/host/lib/libTemplateX.dylib"))
lib.TemplateXEngineCreate.restype = ctypes.c_void_p
lib.TemplateXEngineDestroy.argtypes = [ctypes.c_void_p]
for name in ["TemplateXLoad", "TemplateXDispatch", "TemplateXUpdateData"]:
    function = getattr(lib, name)
    function.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
    function.restype = ctypes.c_char_p
lib.TemplateXDispatchEvent.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p]
lib.TemplateXDispatchEvent.restype = ctypes.c_char_p
lib.TemplateXRender.argtypes = [ctypes.c_void_p, ctypes.c_float]
lib.TemplateXRender.restype = ctypes.c_char_p
Measure = ctypes.CFUNCTYPE(None, ctypes.c_void_p, ctypes.c_char_p, ctypes.c_float, ctypes.c_int, ctypes.c_float, ctypes.c_int, ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float))
@Measure
def measure(context, request, width, width_mode, height, height_mode, out_width, out_height):
    # Deterministic test double; production uses native typography, never this approximation.
    spec = json.loads(request)
    intrinsic = len(spec['text']) * spec['fontSize']
    bound = max(1, width) if width_mode else max(1, intrinsic)
    lines = math.ceil(intrinsic / bound)
    if spec['maxLines']: lines = min(lines, spec['maxLines'])
    out_width[0] = min(intrinsic, bound)
    out_height[0] = lines * spec['fontSize'] * 1.2
lib.TemplateXRenderWithTextMeasurer.argtypes = [ctypes.c_void_p, ctypes.c_float, Measure, ctypes.c_void_p]
lib.TemplateXRenderWithTextMeasurer.restype = ctypes.c_char_p
template = (root / "examples/shared/card.json").read_bytes()
handle = lib.TemplateXEngineCreate()
second = lib.TemplateXEngineCreate()
def render(width=390):
    return json.loads(lib.TemplateXRenderWithTextMeasurer(handle, width, measure, None))
def text(snapshot, name):
    return next(n["text"] for n in snapshot["nodes"] if n["id"] == name)
def event_handle(snapshot, name):
    return next(n["action"].encode() for n in snapshot["nodes"] if n["id"] == name)
def click(name):
    return json.loads(lib.TemplateXDispatch(handle, event_handle(render(), name)))
def update(patch):
    return json.loads(lib.TemplateXUpdateData(handle, json.dumps(patch).encode()))
def load(doc):
    return json.loads(lib.TemplateXLoad(handle, json.dumps(doc).encode()))
try:
    assert json.loads(lib.TemplateXLoad(handle, template)) == {}
    initial = render()
    assert initial["revision"] == 1 and len(initial["nodes"]) == 22
    assert text(initial, "headline") == "今天，专注做好三件事"
    assert text(initial, "compositionClicks/label") == "组合组件 · 点击"
    assert text(initial, "compositionItems/label") == "组合组件 · 列表"
    assert text(initial, "compositionClicks/value") == "未触发"
    assert text(initial, "compositionItems/value") == "3 项"
    assert click("edit") == {}
    edited = render()
    assert text(edited, "headline") == "文本已更新，四端同一份逻辑"
    assert text(edited, "compositionClicks/value") == "已触发"
    assert edited["revision"] == 2
    assert text(edited, "status") == "奇数次点击 · 事件读取最新计数"
    assert click("edit") == {}
    assert text(render(), "status") == "偶数次点击 · 事件读取最新计数"
    assert click("edit") == {}
    assert text(render(), "status") == "奇数次点击 · 事件读取最新计数"
    assert click("refresh") == {}
    refreshed = render()
    assert len(refreshed["nodes"]) == 19
    assert text(refreshed, "compositionItems/value") == "2 项"
    assert refreshed["height"] < initial["height"]
    assert text(refreshed, "tasks/review/title") == "01   验收交互结果"
    assert text(refreshed, "tasks/ship/title") == "02   准备业务接入"
    assert "error" in json.loads(lib.TemplateXDispatch(handle, b"unknown"))
    assert "error" in json.loads(lib.TemplateXLoad(handle, b"{"))
    invalid = json.loads(template)
    invalid["template"]["root"]["children"][1]["id"] = "eyebrow"
    assert "error" in json.loads(lib.TemplateXLoad(handle, json.dumps(invalid).encode()))
    assert render() == refreshed, "invalid update must preserve previous state"
    assert "error" in render(float("nan"))
    assert "error" in render(-1)
    assert json.loads(lib.TemplateXLoad(second, template)) == {}
    other = json.loads(lib.TemplateXRenderWithTextMeasurer(second, 390, measure, None))
    assert text(other, "headline") == text(initial, "headline"), "instances must be isolated"
    assert "error" in json.loads(lib.TemplateXDispatch(second, event_handle(initial, "edit"))), "handles are instance scoped"
    for _ in range(30):
        assert json.loads(lib.TemplateXLoad(handle, template)) == {}
        assert click("refresh") == {}
        assert len(render(320)["nodes"]) == 19
    # Latest state, event payload, one pre-action snapshot and non-executing render.
    demo = json.loads(template)
    nodes = demo["template"]["root"]["children"]
    button = next(n for n in nodes if n["id"] == "edit")
    button["events"]["press"]["params"] = {
        "headline": "${event.payload.title}",
        "status": "${data.headline}",
        "clicks": "${(data.clicks ?? 0) + 1}",
    }
    assert load(demo) == {}, "event-only paths must not evaluate during load/render"
    saved = event_handle(render(), "edit")
    assert update({"headline": "最新值"}) == {}
    for _ in range(3): assert text(render(), "headline") == "最新值"
    assert json.loads(lib.TemplateXDispatchEvent(handle, saved, b'{"title":"clicked"}')) == {}
    assert text(render(), "headline") == "clicked"
    assert text(render(), "status") == "最新值", "params read one pre-action snapshot"
    before = render()
    assert "error" in json.loads(lib.TemplateXDispatch(handle, saved)), "payload cannot leak from previous event"
    assert render() == before
    assert update({"locked": True}) == {}
    assert "error" in json.loads(lib.TemplateXDispatchEvent(handle, saved, b'{"title":"bad"}'))
    assert update({"locked": False}) == {}
    assert load(demo) == {}
    assert "error" in json.loads(lib.TemplateXDispatchEvent(handle, saved, b'{"title":"stale"}')), "reload invalidates handles"
    # Types, optional chain, literal escapes, data must never become executable source.
    demo = json.loads(template)
    headline = demo["template"]["root"]["children"][1]
    headline["props"]["text"] = "${data.user?.name ?? '未填写'}"
    headline["style"]["height"] = "${data.expanded ? 80 : 32}"
    demo["data"]["expanded"] = False
    assert load(demo) == {}
    assert text(render(), "headline") == "未填写"
    assert update({"user": {"name": "${1/0}"}, "expanded": True}) == {}
    snap = render()
    assert text(snap, "headline") == "${1/0}"
    assert next(n["height"] for n in snap["nodes"] if n["id"] == "headline") == 80
    assert "error" in update({"expanded": "yes"}) and render() == snap
    headline["props"]["text"] = "$${data.user.name}"
    assert load(demo) == {} and text(render(), "headline") == "${data.user.name}"
    headline["props"]["text"] = "Hello ${data.user.name}"
    assert load(demo) == {} and text(render(), "headline") == "Hello ${data.user.name}"
    for bad in ["${1}", "${1 +}", "${data.x", {"expr": "'old'"}, {"bind": "headline"}]:
        headline["props"]["text"] = bad
        before = render()
        assert "error" in load(demo) and render() == before
    # Stable-key list handles survive reorder, but never deletion/reinsertion.
    doc = {"template": {"root": {"id": "list", "type": "List", "props": {"items": "${data.items}"},
        "template": {"id": "button", "type": "Button", "props": {"text": "${item.title}"},
            "events": {"press": {"action": "set", "params": {"selected": "${item.title}", "position": "${index}"}}}}}},
        "data": {"items": [{"id": "a", "title": "A"}, {"id": "b", "title": "B"}]}}
    assert load(doc) == {}
    a = event_handle(render(), "list/a/button")
    assert update({"items": [{"id": "b", "title": "B"}, {"id": "a", "title": "new A"}]}) == {}
    assert event_handle(render(), "list/a/button") == a
    assert json.loads(lib.TemplateXDispatch(handle, a)) == {}
    # Expose committed action results by binding them into button text.
    # A second action evaluates current index/title through params; inspect using root size expression.
    assert update({"items": [{"id": "b", "title": "B"}]}) == {}
    assert "error" in json.loads(lib.TemplateXDispatch(handle, a))
    assert update(doc["data"]) == {}
    assert event_handle(render(), "list/a/button") != a
    assert "error" in json.loads(lib.TemplateXDispatch(handle, a))
    before = render()
    assert "error" in update({"items": [{"id": "x", "title": "X"}, {"id": "x", "title": "X"}]})
    assert render() == before
    print("PASS: expressions, typed props/style, late event params, snapshot isolation, event handles, rollback, lifecycle")
finally:
    lib.TemplateXEngineDestroy(handle)
    lib.TemplateXEngineDestroy(second)
