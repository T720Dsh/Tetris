"""UE editor-only candidate import. Refuses existing target assets; no default scene change."""
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
source = root / "Saved/ArtCandidates/Ceramic-v1"
target = "/Game/ArtCandidates/CeramicV2"
eal = unreal.EditorAssetLibrary
names = ["T_Ceramic_BaseColor", "T_Ceramic_Normal", "T_Ceramic_ORM", "M_CeramicCandidate"]
if any(eal.does_asset_exist(target + "/" + name) for name in names):
    raise RuntimeError("Candidate destination exists; refusing overwrite")
for kind in ("BaseColor", "Normal", "ORM"):
    if not (source / ("Ceramic_" + kind + ".png")).is_file():
        raise RuntimeError("Missing generated source")
textures = {}
for kind in ("BaseColor", "Normal", "ORM"):
    task = unreal.AssetImportTask()
    task.filename = str(source / ("Ceramic_" + kind + ".png"))
    task.destination_path = target
    task.destination_name = "T_Ceramic_" + kind
    task.automated = True
    task.replace_existing = False
    task.save = False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset(target + "/T_Ceramic_" + kind)
    if texture is None:
        raise RuntimeError("Texture import failed: " + kind)
    texture.set_editor_property("srgb", kind == "BaseColor")
    if kind == "Normal":
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        # Source is +Y. Convert to UE's DirectX convention; visual validation remains required.
        texture.set_editor_property("flip_green_channel", True)
    elif kind == "ORM":
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    textures[kind] = texture
mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_CeramicCandidate", target, unreal.Material, unreal.MaterialFactoryNew())
if mat is None:
    raise RuntimeError("Material creation failed")
mel = unreal.MaterialEditingLibrary
samples = {}
for index, kind in enumerate(("BaseColor", "Normal", "ORM")):
    sample = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -600, index * 200)
    sample.set_editor_property("texture", textures[kind])
    sample.set_editor_property("sampler_type", {"BaseColor":unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, "Normal":unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, "ORM":unreal.MaterialSamplerType.SAMPLERTYPE_MASKS}[kind])
    samples[kind] = sample
vertex = mel.create_material_expression(mat, unreal.MaterialExpressionVertexColor, -600, -150)
multiply = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -250, 0)
mel.connect_material_expressions(samples["BaseColor"], "RGB", multiply, "A")
if not mel.connect_material_expressions(vertex, "", multiply, "B"):
    raise RuntimeError("Vertex color default output connection failed")
mel.connect_material_property(multiply, "", unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(samples["Normal"], "RGB", unreal.MaterialProperty.MP_NORMAL)
mel.connect_material_property(samples["ORM"], "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
mel.connect_material_property(samples["ORM"], "G", unreal.MaterialProperty.MP_ROUGHNESS)
mel.connect_material_property(samples["ORM"], "B", unreal.MaterialProperty.MP_METALLIC)
mel.recompile_material(mat)
for kind, texture in textures.items():
    if texture.get_editor_property("srgb") != (kind == "BaseColor"):
        raise RuntimeError("sRGB validation failed")
    if not eal.save_loaded_asset(texture):
        raise RuntimeError("Texture save failed")
if not eal.save_loaded_asset(mat):
    raise RuntimeError("Material save failed")
unreal.log("CERAMIC IMPORT: PASS textures=3 material=1 connections=7 default_scene_changed=False visual_review=pending")
