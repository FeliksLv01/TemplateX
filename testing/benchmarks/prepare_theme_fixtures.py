"""Create compact, equal-value inputs for the theme benchmark; never rewrite the shared fixture."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[2]
output = root / "out/theme-benchmark-fixtures"
output.mkdir(parents=True, exist_ok=True)
document = json.loads((root / "examples/shared/theme.json").read_text())
tokens = json.loads((root / "examples/shared/example-theme.json").read_text())["dark"]
for font in tokens["font"].values():
    for key in ("fontSize", "lineHeight"):
        if key in font:
            font[key] *= 1.25
references = []


def resolve(value):
    if isinstance(value, dict):
        return {key: resolve(child) for key, child in value.items()}
    if isinstance(value, list):
        return [resolve(child) for child in value]
    if isinstance(value, str) and value.startswith("${theme.") and value.endswith("}"):
        references.append(value)
        result = tokens
        for key in value[8:-1].split("."):
            result = result[key]
        return result
    return value


literal = resolve(document)
for name, value in (("expression", document), ("literal", literal), ("tokens", tokens)):
    (output / f"{name}.json").write_text(json.dumps(value, ensure_ascii=False, separators=(",", ":")))
print(f"{output}: {len(references)} theme references, {len(set(references))} unique expressions")
