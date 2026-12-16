"""Validate the study's graph wiring and compile its material expressions offline.

Run with a Python 3 interpreter and pass the Windows SDK x64 dxc.exe path.
The test uses no Unreal installation, GPU, world or player profile.
"""

from pathlib import Path
import re
import subprocess
import sys
import tempfile
import types

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / "Content/Python"))
sys.modules["unreal"] = types.SimpleNamespace(MaterialEditingLibrary=None, EditorAssetLibrary=None)

import BuildLumeLight
import GraphicsStudy


class Graph:
    def __init__(self, builder, package):
        self.sources = {}
        self.outputs = {}
        builder(self)
        # The editor preserves existing packages on regeneration. A successful
        # commandlet alone cannot detect stale custom code in those assets.
        data = (root / "Content" / package).read_bytes()
        for label, _, code in self.outputs.values():
            if label and code.strip().encode("utf-8") not in data:
                raise ValueError(f"{package} is missing the expression for {label}")

    def shader(self, prop, label, inputs, code):
        assert prop not in self.outputs
        self.outputs[prop] = (label, inputs, code)

    def node(self, *args):
        return args

    def value(self, prop, number):
        self.shader(prop, "", (), "return %s;" % number)


def compile_expression(prop, expression, compiler, workspace):
    _, inputs, code = expression
    dimensions = {"Site": 3, "BedCentre": 3, "Dye": 3, "ViewRay": 3, "FilmNormal": 3,
                  "SurfaceUV": 2, "TissueUV": 2}
    fields = ["float%d %s : TEXCOORD%d" % (dimensions.get(key, 1), key, i)
              for i, key in enumerate(inputs)]
    size = 1 if prop == "ROUGHNESS" else 3
    source = "#define PIXELSHADER 1\nfloat%d main(%s) : SV_Target {\n%s\n}" % (
        size, ", ".join(fields), code)
    path = workspace / "Expression.hlsl"
    path.write_text(source, encoding="utf-8")
    result = subprocess.run([compiler, "-T", "ps_6_0", "-E", "main", "-O3", str(path)],
                            check=True, stdout=subprocess.PIPE, text=True, cwd=workspace)
    return result.stdout


def check(study, folder):
    outputs = {"Glass8": {"EMISSIVE_COLOR"}, "Stone8": {"BASE_COLOR"},
               "Water8": {"BASE_COLOR", "ROUGHNESS", "EMISSIVE_COLOR"}}
    config = (root / "Config/Custom/GraphicsStudy/DefaultEngine.ini").read_text()
    assert folder == "/Game/GraphicsStudy"
    assert set(outputs) == {item[0] for item in study}
    assert config.count("+PackageRedirects=") == len(study)
    with tempfile.TemporaryDirectory() as temp:
        for key, shader, blend, graph in study:
            redirect = f'(OldName="/Game/Lumen/M_{key}",NewName="{folder}/M_{key}")'
            assert redirect in config
            stock = next(p for p in BuildLumeLight.PRESETS if p[0] == key)
            assert stock[1:3] == (shader, blend)
            before = Graph(stock[-1], f"Lumen/M_{key}.uasset")
            after = Graph(graph, f"GraphicsStudy/M_{key}.uasset")
            assert before.sources == after.sources
            assert before.outputs.keys() == after.outputs.keys()
            changes = set()
            for prop, candidate in after.outputs.items():
                control = before.outputs[prop]
                if control == candidate:
                    continue
                changes.add(prop)
                assert control[:2] == candidate[:2]
                # Count SSA result assignments for relative complexity only.
                # GPU timing and instruction counts require separate measurements.
                listings = [compile_expression(prop, expr, sys.argv[1], Path(temp))
                            for expr in (control, candidate)]
                counts = [len(re.findall(r"^\s*%\d+ = ", listing, re.MULTILINE))
                          for listing in listings]
                assert min(counts) > 0
                print(key, prop, "DXIL assignments", *counts)
            assert changes == outputs[key]


if __name__ == "__main__":
    GraphicsStudy.build = check
    GraphicsStudy.build_study(BuildLumeLight.PRESETS)
