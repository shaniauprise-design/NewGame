import bpy, math, os
from mathutils import Vector
b=bpy
b.ops.object.select_all(action='SELECT')
b.ops.object.delete(use_global=False)
base=os.getcwd()
def mat(name,c,metal=0,rough=.5,emit=0):
 m=b.data.materials.new(name); m.diffuse_color=(*c,1);m.use_nodes=True
 n=m.node_tree.nodes.get('Principled BSDF')
 n.inputs['Base Color'].default_value=(*c,1)
 n.inputs['Metallic'].default_value=metal
 n.inputs['Roughness'].default_value=rough
 if emit:
  n.inputs['Emission Color'].default_value=(*c,1);n.inputs['Emission Strength'].default_value=emit
 return m
bronze=mat('Bronze | brushed and fingerprinted',(.31,.19,.096),.88,.34)
nodes=bronze.node_tree.nodes;links=bronze.node_tree.links;pc=nodes.get('Principled BSDF')
def tex(path,colorspace):
 t=nodes.new('ShaderNodeTexImage');t.image=b.data.images.load(os.path.join(base,path));t.image.colorspace_settings.name=colorspace;t.image.pack()
 return t
links.new(tex('stn_bronze_base.png','sRGB').outputs['Color'],pc.inputs['Base Color'])
links.new(tex('stn_bronze_roughness.png','Non-Color').outputs['Color'],pc.inputs['Roughness'])
t=tex('stn_metal_normal.png','Non-Color'); normal=nodes.new('ShaderNodeNormalMap');normal.inputs['Strength'].default_value=.055
links.new(t.outputs['Color'],normal.inputs['Color']);links.new(normal.outputs['Normal'],pc.inputs['Normal'])
trim=mat('Dark bronze edge',(.17,.095,.046),.85,.41)
steel=mat('Slot screws | nickel',(.39,.40,.39),.9,.27)
plastic=mat('Charcoal phenolic',(.024,.027,.028),.0,.31)
seam=mat('Dark recess gasket',(.008,.007,.008),.0,.64)
etch=mat('Aged off-white paint',(.65,.55,.4),.15,.6)
amber=mat('Amber call lamp',(.93,.22,.028),.05,.33,2.3)
cardred=mat('Access card | brick red polymer',(.26,.021,.016),0,.5)
carddark=mat('Card print | deep oxblood',(.063,.012,.014),0,.59)
cardink=mat('Card print | warm ivory',(.74,.60,.44),0,.55)
def bevel(ob,width,segments=3):
 if width:
  md=ob.modifiers.new('Machined radii','BEVEL');md.width=width;md.segments=segments
  md=ob.modifiers.new('Face-weighted normals','WEIGHTED_NORMAL')
def box(name,loc,dim,m,be=.001):
 b.ops.mesh.primitive_cube_add(size=1,location=loc);o=b.context.object;o.name=name;o.dimensions=dim
 b.ops.object.transform_apply(location=False,rotation=False,scale=True)
 o.data.materials.append(m);bevel(o,be)
 return o
def cyl(name,x,y,z,r,d,m,edges=48):
 b.ops.mesh.primitive_cylinder_add(vertices=edges,radius=r,depth=d,location=(x,y,z),rotation=(math.pi/2,0,0))
 o=b.context.object;o.name=name;o.data.materials.append(m);bevel(o,min(.0007,d/3))
 for p in o.data.polygons:
  if len(p.vertices)==4:p.use_smooth=True
 return o
def text(name,body,loc,size,m,center=True):
 c=b.data.curves.new(name,type='FONT');c.body=body;c.size=size;c.align_x='CENTER' if center else 'LEFT';c.align_y='CENTER';c.space_character=1.08
 o=b.data.objects.new(name,c);b.context.collection.objects.link(o);o.location=loc;o.rotation_euler=(math.pi/2,0,0);c.materials.append(m)
 b.ops.object.select_all(action='DESELECT');o.select_set(True);b.context.view_layer.objects.active=o;b.ops.object.convert(target='MESH')
 return b.context.object
def tri(name,x,y,z,up,m):
 radius=.012
 points=[(x,y,z+up*radius),(x-radius*.87,y,z-up*radius*.58),(x+radius*.87,y,z-up*radius*.58)]
 me=b.data.meshes.new(name);me.from_pydata(points,[],[(0,1,2) if up==1 else (0,2,1)]);me.update()
 ob=b.data.objects.new(name,me);b.context.collection.objects.link(ob);me.materials.append(m);return ob
prop=[]
def p(o):prop.append(o);return o
p(box('01 back housing',(0,.006,0),(.132,.019,.289),trim,.005))
p(box('02 gasket',(0,-.0043,0),(.135,.003,.291),seam,.0034))
p(box('03 front plate',(0,-.008,0),(.138,.008,.296),bronze,.006))
for z,up in ((.047,1),(-.044,-1)):
 p(cyl('Machined bezel',0,-.0125,z,.029,.004,trim))
 p(cyl('Dark reveal',0,-.0146,z,.025,.003,plastic))
 p(cyl('Worn pressure button',0,-.0165,z,.0225,.003,plastic))
 p(tri('Recessed-style direction symbol',0,-.01815,z,up,amber if up==1 else etch))
for z,rot in ((.122,.30),(-.122,-.48)):
 p(cyl('Screw counterbore',0,-.0127,z,.005,.001,seam,24))
 p(cyl('Fastener head',0,-.0136,z,.0037,.0015,steel,24))
 sc=p(box('Screwdriver slot',(0,-.0144,z),(.0062,.0003,.00073),seam,.00015));sc.rotation_euler.y=rot
p(text('Floor-panel engraving','SERVICE',(0,-.01219,.091),.008,etch))
p(text('Unit serial','04   •   18',(0,-.01219,-.101),.0045,etch))
card=[]
def c(o):card.append(o);return o
c(box('Keycard body',(0,0,0),(.0856,.00076,.05398),cardred,.00032))
c(box('Magnetic stripe',(0,.000395,.012),(.084,.00005,.012),plastic,.00002))
c(box('Printed underline',(0,-.000415,-.008),(.071,.00005,.00055),cardink,.00002))
c(text('Card brand','NIGHT SERVICE',(0,-.00044,.006),.006,cardink))
c(text('Card designation','STAFF ACCESS  /  04',(-.0355,-.00044,-.015),.0038,cardink,False))
for i in range(8):
 w=.0007 if i%3 else .0014
 c(box('Asset tag stripe',(.017+i*.0024,-.00043,.016), (w,.00005,.0038),carddark,.00002))
def export(items,name):
 b.ops.object.select_all(action='DESELECT')
 for o in items:o.select_set(True)
 b.ops.export_scene.gltf(filepath=os.path.join(base,name),export_format='GLB',use_selection=True,export_apply=True,export_yup=True,export_texcoords=True,export_normals=True,export_tangents=True)
export(prop,'STN_Elevator_Call_Panel.glb')
export(card,'STN_Service_Keycard.glb')
# Presentation fixtures, intentionally not part of either mesh export.
for o in card:
 o.location.x+=.119; o.location.z-=.065; o.location.y-=.032
wood=mat('Studio fixture | dark walnut',(.046,.027,.019),0,.44)
n=wood.node_tree.nodes;ln=wood.node_tree.links
tc=n.new('ShaderNodeTexCoord');v=n.new('ShaderNodeVectorMath');v.operation='MULTIPLY';v.inputs[1].default_value=(34,12,1.9)
noise=n.new('ShaderNodeTexNoise');noise.inputs['Scale'].default_value=6;noise.inputs['Detail'].default_value=4
ramp=n.new('ShaderNodeValToRGB');ramp.color_ramp.elements[0].position=.18;ramp.color_ramp.elements[0].color=(.016,.009,.006,1);ramp.color_ramp.elements[1].position=.82;ramp.color_ramp.elements[1].color=(.083,.049,.030,1)
ln.new(tc.outputs['Generated'],v.inputs[0]);ln.new(v.outputs[0],noise.inputs['Vector']);ln.new(noise.outputs['Fac'],ramp.inputs[0]);ln.new(ramp.outputs[0],n.get('Principled BSDF').inputs['Base Color'])
box('Walnut backing',(.036,.04,.0),(.76,.061,1.12),wood,.005)
box('Keycard sample support',(.119,-.015,-.069),(.056,.032,.034),trim,.001)
def point(o,target):o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler()
def light(n,loc,t,power,sz,color):
 d=b.data.lights.new(n,'AREA');o=b.data.objects.new(n,d);b.context.collection.objects.link(o);o.location=loc;d.energy=power;d.shape='DISK';d.size=sz;d.color=color;point(o,t)
light('Large amber key',(-.27,-.42,.38),(0,0,0),13,.35,(1,.77,.55))
light('Cool edge',(.36,-.14,.12),(.05,0,0),8,.24,(.49,.66,1))
light('Soft fill',(-.14,-.24,-.24),(0,0,0),3,.21,(1,.87,.72))
cam=b.data.cameras.new('Studio camera');ob=b.data.objects.new('Studio camera',cam);b.context.collection.objects.link(ob)
ob.location=(.25,-.65,.145);point(ob,(.048,0,-.003));cam.lens=67
sc=b.context.scene;sc.camera=ob;sc.world.use_nodes=True;sc.world.node_tree.nodes.get('Background').inputs[1].default_value=.18
sc.render.engine='CYCLES';sc.cycles.samples=40;sc.cycles.use_denoising=False
sc.render.resolution_x=900;sc.render.resolution_y=900;sc.render.resolution_percentage=100
sc.render.threads_mode='FIXED';sc.render.threads=6
sc.view_settings.view_transform='AgX'
sc.render.image_settings.file_format='PNG';sc.render.filepath=os.path.join(base,'STN_Asset_Preview.png')
b.ops.render.render(write_still=True)
