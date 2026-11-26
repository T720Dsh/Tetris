"""Read-only candidate graph audit. No asset saves or scene changes."""
import json
from pathlib import Path
import unreal
root = "/Game/ArtCandidates/CeramicV1"
mat = unreal.load_asset(root + "/M_CeramicCandidate")
if mat is None:
    raise RuntimeError("Missing material")
mel = unreal.MaterialEditingLibrary
properties = {
    "base": unreal.MaterialProperty.MP_BASE_COLOR,
    "normal": unreal.MaterialProperty.MP_NORMAL,
    "ao": unreal.MaterialProperty.MP_AMBIENT_OCCLUSION,
    "roughness": unreal.MaterialProperty.MP_ROUGHNESS,
    "metallic": unreal.MaterialProperty.MP_METALLIC,
}
result = {}
for name, prop in properties.items():
    node = mel.get_material_property_input_node(mat, prop)
    result[name] = {"node": node.get_class().get_name() if node else None,
                    "output": mel.get_material_property_input_node_output_name(mat, prop)}
for kind in ("BaseColor", "Normal", "ORM"):
    tex = unreal.load_asset(root + "/T_Ceramic_" + kind)
    if tex is None:
        raise RuntimeError("Missing texture " + kind)
    result[kind] = {"srgb": tex.get_editor_property("srgb"),
                    "compression": str(tex.get_editor_property("compression_settings"))}
assert all(result[name]["node"] for name in properties), result
assert result["base"]["node"] == "MaterialExpressionMultiply", result
assert result["ao"]["output"] == "R" and result["roughness"]["output"] == "G" and result["metallic"]["output"] == "B", result
assert result["BaseColor"]["srgb"] and not result["Normal"]["srgb"] and not result["ORM"]["srgb"], result
Path(unreal.Paths.project_saved_dir(), "Logs", "T3_ceramic_graph.json").write_text(json.dumps(result,indent=2),encoding="utf-8")
unreal.log("CERAMIC GRAPH: PASS visual_review=pending")
