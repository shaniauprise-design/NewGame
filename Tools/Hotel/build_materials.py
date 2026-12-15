"""UE 5.9 PythonScript commandlet. Regenerate only the eleven owned finish graphs."""
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0, str(Path(__file__).resolve().parent))
from route import FINISH

lib = ue.MaterialEditingLibrary
assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
asset_tools = ue.AssetToolsHelpers.get_asset_tools()
folder = "/Game/Hotel/Finishes"


def expression(material, kind, x, y):
    node = lib.create_material_expression(material, kind, x, y)
    if not node:
        raise RuntimeError(f"Cannot create {kind} in {material.get_name()}")
    return node


def wire(source, target, pin):
    if not lib.connect_material_expressions(source, "", target, pin):
        raise RuntimeError(f"Cannot connect {source.get_name()} to {target.get_name()}.{pin}")


def output(node, prop):
    if not lib.connect_material_property(node, "", prop):
        raise RuntimeError(f"Cannot connect {node.get_name()} to {prop}")


# World-space centimeters keep the grain consistent on long stretched trim pieces.
patterns={
    "wood":"float t=p.z*.023; float g=sin(p.x*2.3+p.y*.6+2*sin(t+p.x*.053)); return .93+.065*g+.035*sin(3.1*g+p.x*9.4);",
    "stone":"float vein=abs(sin(dot(p,float3(.017,.025,.013))+.6*sin(p.x*.049+p.z*.041)+.26*sin(p.y*.081))); return .94+.17*(1-smoothstep(.015,.08,vein));",
    "metal":"float grain=(p.z+p.y)*17.0; return .98+.02*sin(grain)/(1+fwidth(grain));",
    "weave":"float2 yarn=p.xy*float2(11,16); float2 w=cos(yarn)/(1+fwidth(yarn)); return .94+dot(w,float2(.04,.02));",
}


def build_finish(name, rgb, rough, metal, pattern):
    asset_name = "M_NS_" + name
    path = folder + "/" + asset_name
    if assets.does_asset_exist(path):
        mat = assets.load_asset(path)
    else:
        mat = asset_tools.create_asset(asset_name, folder, ue.Material, ue.MaterialFactoryNew())
    if not isinstance(mat, ue.Material):
        raise RuntimeError(f"Expected a material at {path}")

    lib.delete_all_material_expressions(mat)
    color = expression(mat, ue.MaterialExpressionConstant3Vector, -420, 0)
    color.set_editor_property("constant", ue.LinearColor(*rgb, 1.0))
    shade = None
    if pattern in ("wood", "stone", "metal", "weave"):
        position = expression(mat, ue.MaterialExpressionWorldPosition, -860, 160)
        shade = expression(mat, ue.MaterialExpressionCustom, -620, 160)
        # UE 5.9 exposes named custom inputs on the editing library.
        if lib.add_custom_input(shade, "p") < 0:
            raise RuntimeError(f"Cannot create the world position input for {path}")
        shade.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT1)
        shade.set_editor_property("code", patterns[pattern])
        wire(position, shade, "p")
        tint = expression(mat, ue.MaterialExpressionMultiply, -120, 0)
        wire(color, tint, "A")
        wire(shade, tint, "B")
        color = tint
    output(color, ue.MaterialProperty.MP_BASE_COLOR)

    roughness = expression(mat, ue.MaterialExpressionConstant, -420, 290)
    roughness.set_editor_property("r", rough)
    if shade is not None:
        variation = expression(mat, ue.MaterialExpressionMultiply, -120, 290)
        wire(roughness, variation, "A")
        wire(shade, variation, "B")
        roughness = variation
    output(roughness, ue.MaterialProperty.MP_ROUGHNESS)
    metallic = expression(mat, ue.MaterialExpressionConstant, -120, 370)
    metallic.set_editor_property("r", metal)
    output(metallic, ue.MaterialProperty.MP_METALLIC)
    if pattern == "lamp":
        lamp = expression(mat, ue.MaterialExpressionConstant3Vector, -140, 450)
        lamp.set_editor_property("constant", ue.LinearColor(4, 2.8, 1.55, 1))
        output(lamp, ue.MaterialProperty.MP_EMISSIVE_COLOR)
    # Ensure the instanced gallery batches have the correct shader permutation at cook time.
    lib.set_material_usage(mat, ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    lib.recompile_material(mat)
    if not assets.save_loaded_asset(mat, False):
        raise RuntimeError(f"Save failed for {path}")


if not assets.does_directory_exist(folder) and not assets.make_directory(folder):
    raise RuntimeError(f"Cannot create {folder}")
for finish, settings in FINISH.items():
    build_finish(finish, *settings)
ue.log(f"STN_FINISHES_SAVED={len(FINISH)}")
