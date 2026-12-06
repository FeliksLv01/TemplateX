"""Project the catalog's scalar defaults into the native binary codec."""
import json
import runpy
import sys
from pathlib import Path

rows = []
for field, policy in runpy.run_path(sys.argv[1])["FIELDS"].items():
    if "default" in policy:
        domain, key = field.split(":")
        value = json.dumps(policy["default"])
        if isinstance(policy["default"], str):
            value = f"json::StringRef({value})"
        rows.append(f'if (domain == {int(domain == "style")} && key == "{key}") return J({value});')
Path(sys.argv[2]).write_text("\n".join(rows) + "\n")
