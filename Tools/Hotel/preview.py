"""CPU asset inspection render. Run with Blender -b -P preview.py -- image.jpg."""
import sys, re, math
from pathlib import Path
import bpy
from mathutils import Vector
sys.path.insert(0,str(Path(__file__).resolve().parent))
from route import parts, lamps, FINISH

bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=96
scene.cycles.sample_clamp_indirect=1.5
scene.cycles.sample_clamp_direct=4.0
scene.cycles.use_denoising=False
scene.world=bpy.data.worlds.new('Inspection world')
scene.world.color=(.06,.06,.06)
materials={}
for name,(rgb,rough,metal,pattern) in FINISH.items():
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    nodes=mat.node_tree.nodes
    link=mat.node_tree.links.new
    shader=nodes.get('Principled BSDF')
    shader.inputs['Roughness'].default_value=rough
    shader.inputs['Metallic'].default_value=metal
    tex=nodes.new('ShaderNodeTexCoord')
    mapping=nodes.new('ShaderNodeVectorMath')
    mapping.operation='MULTIPLY'
    mapping.inputs[1].default_value={'wood':(6,7,.4),'metal':(1,2,100),'weave':(78,85,2)}.get(pattern,(1,1,1))
    link(tex.outputs['Object'],mapping.inputs[0])
    noise=nodes.new('ShaderNodeTexNoise')
    link(mapping.outputs[0],noise.inputs[0])
    noise.inputs['Scale'].default_value=3.1
    ramp=nodes.new('ShaderNodeValToRGB')
    for e,k in zip(ramp.color_ramp.elements,(.68,1.25)):
        e.color=(*[c*k for c in rgb],1)
    link(noise.outputs['Fac'],ramp.inputs[0])
    link(ramp.outputs[0],shader.inputs['Base Color'])
    if pattern=='lamp':
        shader.inputs['Emission Color'].default_value=(1,.67,.36,1)
        shader.inputs['Emission Strength'].default_value=4
    materials[name]=mat

def box(name,pos,size):
    bpy.ops.mesh.primitive_cube_add(size=1,location=[v*.01 for v in pos])
    obj=bpy.context.object
    obj.dimensions=[v*.01 for v in size]
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    obj.data.materials.append(materials[name])
    edge=obj.modifiers.new('Inspection edge bevel','BEVEL')
    edge.width=min(.004,min(size)*.002)
    edge.segments=2
    obj.modifiers.new('Normals','WEIGHTED_NORMAL')
layout=(Path(__file__).resolve().parents[2]/'Source/StealTheNoise/HotelLayout.h').read_text()
for n,p,s in re.findall(r'\{TEXT\("([^"]+)"\), FVector\(([^)]+)\), FVector\(([^)]+)\)',layout):
    if n in ('Banquette','RadioCabinet'):
        continue
    box('Pietra' if 'Slab' in n else 'Limestone',[float(v) for v in p.split(',')],[float(v) for v in s.split(',')])
for mat,pos,size in parts:
    if pos[2]>310:
        box(mat,pos,size)
# Fallback interaction plate on the upper call pedestal.
box('Bronze',(-390,330,475),(16,6,29))
for pos,lum,k,r in lamps:
    if pos[2]<360:
        continue
    bpy.ops.object.light_add(type='POINT',location=[v*.01 for v in pos])
    light=bpy.context.object.data
    light.energy=lum*.11
    light.color=(1,.76 if k>3000 else .68,.50 if k>3000 else .38)
    light.shadow_soft_size=.09

lounge='--lounge' in sys.argv
bpy.ops.object.camera_add(location=(-3.72,-2.43,5.28) if lounge else (-6.25,.63,5.20))
camera=bpy.context.object
camera.rotation_euler=(Vector((-6.98,-6.61,4.96) if lounge else (-3.15,4.55,4.98))-camera.location).to_track_quat('-Z','Y').to_euler()
camera.data.lens=25
scene.camera=camera
scene.render.resolution_x=960
scene.render.resolution_y=540
scene.render.resolution_percentage=100
scene.view_settings.exposure=.55
scene.render.image_settings.file_format='JPEG'
scene.render.image_settings.quality=87
scene.render.filepath=sys.argv[-1]
bpy.ops.render.render(write_still=True)
