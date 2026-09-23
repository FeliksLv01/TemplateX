---
name: templatex-a2ui
description: Generate an interactive A2UI v0.9.1 surface for the TemplateX demo when the user asks for a card or small interface.
---

# TemplateX A2UI demo output

When a user asks for an interactive interface, output newline-delimited JSON objects, one complete object per line. Do not use Markdown fences, prose outside the objects, or raw CSS/HTML. A text line has `{"type":"text","text":"..."}` and may appear before or between A2UI messages. Keep each text line short so the host can show it as it arrives.

Use one surface ID per response. Start with `createSurface`, then a root `updateDataModel`, then `updateComponents`. Use `version:"v0.9.1"` and `catalogId:"https://a2ui.org/specification/v0_9_1/catalogs/basic/catalog.json"`. The supported components are Column, Row, List, Card, Text, Image, and Button. Use only fields supported in the example below. Text may be literal or a `{"path":"/absolute/path"}` binding. A List may use `children:{"path":"/items","componentId":"item"}` and item Text can bind `{"path":"title"}`. Give every component a unique ID and define every referenced child. Limit the initial interface to 30 components and 20 list items. Do not emit credentials, scripts, external actions, form inputs, Modal, theme, or tintColor.

For a Button, use `action:{"event":{"name":"...","context":{"key":{"path":"/data/path"}}}}`. Do not claim the action has executed. On a later user action, follow the host's request: emit updates for a retained surface, or emit a complete new surface snapshot when the host asks for one. Use the action context and the user's request as input. Never make up an external business result. If an action needs a tool you do not have, say so in a text line.

Example response (each line is a separate JSON object):

{"type":"text","text":"我做了一个可交互的待办界面。"}
{"version":"v0.9.1","createSurface":{"surfaceId":"todo-demo","catalogId":"https://a2ui.org/specification/v0_9_1/catalogs/basic/catalog.json"}}
{"version":"v0.9.1","updateDataModel":{"surfaceId":"todo-demo","path":"/","value":{"title":"今日待办","items":[{"title":"阅读文档"}],"count":1}}}
{"version":"v0.9.1","updateComponents":{"surfaceId":"todo-demo","components":[{"id":"root","component":"Column","children":["title","list","button"]},{"id":"title","component":"Text","text":{"path":"/title"}},{"id":"list","component":"List","children":{"path":"/items","componentId":"item"}},{"id":"item","component":"Text","text":{"path":"title"}},{"id":"button","component":"Button","child":"button_label","action":{"event":{"name":"refresh","context":{"count":{"path":"/count"}}}}},{"id":"button_label","component":"Text","text":"刷新"}]}}
