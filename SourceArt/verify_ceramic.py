"""Read-only candidate graph audit. No asset saves or scene changes."""
import json
from pathlib import Path
import unreal
root = "/Game/ArtCandidates/CeramicV2"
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
# Audit actual upstream sources, not just output labels on connected nodes.
base = mel.get_material_property_input_node(mat, properties["base"])
inputs = mel.get_inputs_for_material_expression(mat, base)
if len(inputs) != 2:
    raise RuntimeError("BaseColor multiply requires two upstream nodes")
classes = sorted(node.get_class().get_name() for node in inputs if node)
if classes != ["MaterialExpressionTextureSample", "MaterialExpressionVertexColor"]:
    raise RuntimeError("Unexpected BaseColor sources: " + str(classes))
base_sample = next(node for node in inputs if node.get_class().get_name() == "MaterialExpressionTextureSample")
if base_sample.get_editor_property("texture") != unreal.load_asset(root + "/T_Ceramic_BaseColor"):
    raise RuntimeError("Wrong BaseColor texture")
for name, kind in (("normal", "Normal"), ("ao", "ORM"), ("roughness", "ORM"), ("metallic", "ORM")):
    node = mel.get_material_property_input_node(mat, properties[name])
    if node is None or node.get_editor_property("texture") != unreal.load_asset(root + "/T_Ceramic_" + kind):
        raise RuntimeError("Incorrect texture dependency: " + name)
normal = unreal.load_asset(root + "/T_Ceramic_Normal")
orm = unreal.load_asset(root + "/T_Ceramic_ORM")
if normal.get_editor_property("compression_settings") != unreal.TextureCompressionSettings.TC_NORMALMAP:
    raise RuntimeError("Normal compression mismatch")
if orm.get_editor_property("compression_settings") != unreal.TextureCompressionSettings.TC_MASKS:
    raise RuntimeError("ORM compression mismatch")
result["upstream_verified"] = True
result["base_upstream_classes"] = classes
assert all(result[name]["node"] for name in properties), result
assert result["base"]["node"] == "MaterialExpressionMultiply", result
assert result["ao"]["output"] == "R" and result["roughness"]["output"] == "G" and result["metallic"]["output"] == "B", result
assert result["BaseColor"]["srgb"] and not result["Normal"]["srgb"] and not result["ORM"]["srgb"], result
Path(unreal.Paths.project_saved_dir(), "Logs", "T3_ceramic_graph.json").write_text(json.dumps(result,indent=2),encoding="utf-8")
unreal.log("CERAMIC GRAPH: PASS visual_review=pending")
