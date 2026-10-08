"""Exercise the npm-free build gate against stale input and output files."""
import importlib.util
import json
import os
import subprocess
import shutil
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("projection", ROOT / "tools/generate_component_properties.py")
projection = importlib.util.module_from_spec(spec)
spec.loader.exec_module(projection)


class NativeContractGateTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.root = Path(self.directory.name)
        model = json.loads((ROOT / "catalog/generated-type-model.json").read_text())
        for relative in [*model["inputs"], *model["nativeOutputs"], "catalog/generated-type-model.json"]:
            destination = self.root / relative
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(ROOT / relative, destination)
        projection.ROOT = self.root
        projection.SOURCE = self.root / "catalog/generated-type-model.json"

    def tearDown(self):
        projection.ROOT = ROOT
        projection.SOURCE = ROOT / "catalog/generated-type-model.json"
        self.directory.cleanup()

    def test_current_contract(self):
        components, fields = projection.catalog()
        self.assertIn("List", components)
        items = next(field for field in fields if field["name"] == "items")
        self.assertEqual(items["projection"], "document")

    def test_added_contract_requires_regeneration(self):
        (self.root / "catalog/components/new.ts").write_text("export interface NewProps {}")
        with self.assertRaisesRegex(ValueError, "inventory"):
            projection.catalog()

    def test_modified_contract_requires_regeneration(self):
        file = self.root / "catalog/shared/listRender.ts"
        file.write_text(file.read_text() + "\n")
        with self.assertRaisesRegex(ValueError, "stale type contract"):
            projection.catalog()

    def test_modified_native_output_requires_regeneration(self):
        (self.root / "platform/apple/swift/TXGeneratedComponentTypes.swift").write_text("invalid")
        with self.assertRaisesRegex(ValueError, "stale type contract"):
            projection.catalog()

    def assert_generation_rejected(self, declaration, expected):
        (self.root / "catalog/shared/listRender.ts").write_text(declaration)
        result = subprocess.run(
            ["node", str(self.root / "tools/codegen/generate.cjs"), "--check"],
            capture_output=True, text=True,
            env={**os.environ, "NODE_PATH": str(ROOT / "tools/codegen/node_modules")},
        )
        self.assertNotEqual(result.returncode, 0)
        self.assertIn(expected, result.stderr)

    def test_methods_are_not_type_fields(self):
        self.assert_generation_rejected(
            "export interface ListRenderProps { orientation: string; scroll(): void; }",
            "cannot contain methods",
        )

    def test_utility_inheritance_cannot_silently_drop_fields(self):
        self.assert_generation_rejected(
            "export interface ListRenderProps extends Pick<{orientation:string}, 'orientation'> {}",
            "not utility/generic inheritance",
        )

    def test_unknown_component_requires_runtime_policy(self):
        model = json.loads(projection.SOURCE.read_text())
        model["components"]["New"] = {"groups": []}
        projection.SOURCE.write_text(json.dumps(model))
        with self.assertRaisesRegex(ValueError, "missing component runtime policy"):
            projection.catalog()


if __name__ == "__main__":
    unittest.main()
