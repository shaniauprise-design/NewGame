"""Run via UnrealEditor-Cmd -run=pythonscript after the editor target builds."""
import sys
from pathlib import Path
import unreal as ue
sys.path.insert(0,str(Path(__file__).resolve().parent))
from route import FINISH

lib=ue.MaterialEditingLibrary
asset_tools=ue.AssetToolsHelpers.get_asset_tools()
folder="/Game/Hotel/Finishes"
ue.EditorAssetLibrary.make_directory(folder)

def expr(mat,kind,x,y):
    return lib.create_material_expression(mat,kind,x,y)

# World-space centimeters keep the grain consistent on long stretched trim pieces.
patterns={
    "wood":"float t=p.z*.023; float g=sin(p.x*2.3+p.y*.6+2*sin(t+p.x*.053)); return .93+.065*g+.035*sin(3.1*g+p.x*9.4);",
    "stone":"float vein=abs(sin(dot(p,float3(.017,.025,.013))+.6*sin(p.x*.049+p.z*.041)+.26*sin(p.y*.081))); return .94+.17*(1-smoothstep(.015,.08,vein));",
    "metal":"float grain=(p.z+p.y)*17.0; return .98+.02*sin(grain)/(1+fwidth(grain));",
    "weave":"float2 yarn=p.xy*float2(11,16); float2 w=cos(yarn)/(1+fwidth(yarn)); return .94+dot(w,float2(.04,.02));",
    "paint":"return 1.0;",
    "lamp":"return 1.0;",
}
for name,(rgb,rough,metal,pattern) in FINISH.items():
    path=folder+"/M_NS_"+name
    mat=ue.load_asset(path) if ue.EditorAssetLibrary.does_asset_exist(path) else asset_tools.create_asset("M_NS_"+name,folder,ue.Material,ue.MaterialFactoryNew())
    if not mat:
        raise RuntimeError(path)
    lib.delete_all_material_expressions(mat)
    color=expr(mat,ue.MaterialExpressionConstant3Vector,-400,0)
    color.set_editor_property("constant",ue.LinearColor(*rgb,1))
    pos=expr(mat,ue.MaterialExpressionWorldPosition,-820,160)
    shade=expr(mat,ue.MaterialExpressionCustom,-560,160)
    pin=ue.CustomInput()
    pin.set_editor_property("input_name","p")
    shade.set_editor_property("inputs",[pin])
    shade.set_editor_property("output_type",ue.CustomMaterialOutputType.CMOT_FLOAT1)
    shade.set_editor_property("code",patterns[pattern])
    if not lib.connect_material_expressions(pos,"",shade,"p"):
        raise RuntimeError("World position input: "+name)
    tint=expr(mat,ue.MaterialExpressionMultiply,-150,0)
    lib.connect_material_expressions(color,"",tint,"A")
    lib.connect_material_expressions(shade,"",tint,"B")
    lib.connect_material_property(tint,"",ue.MaterialProperty.MP_BASE_COLOR)
    for value,prop,y in ((rough,ue.MaterialProperty.MP_ROUGHNESS,260),(metal,ue.MaterialProperty.MP_METALLIC,330)):
        node=expr(mat,ue.MaterialExpressionConstant,-120,y)
        node.set_editor_property("r",value)
        if prop==ue.MaterialProperty.MP_ROUGHNESS and pattern in ("wood","stone","metal","weave"):
            # Reuse the filtered grain as subtle correlated roughness variation.
            variation=expr(mat,ue.MaterialExpressionMultiply,80,y)
            lib.connect_material_expressions(node,"",variation,"A")
            lib.connect_material_expressions(shade,"",variation,"B")
            node=variation
        if not lib.connect_material_property(node,"",prop):
            raise RuntimeError("Material property connection failed: "+name)
    if pattern=="lamp":
        lamp=expr(mat,ue.MaterialExpressionConstant3Vector,-140,430)
        lamp.set_editor_property("constant",ue.LinearColor(4,2.8,1.55,1))
        lib.connect_material_property(lamp,"",ue.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat,False):
        raise RuntimeError("Save failed: "+path)
