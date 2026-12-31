"""Create a linked Blender design archive with one scene per rig."""
import bpy,json,struct,math
from mathutils import Vector
from pathlib import Path
root=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
twin='--latina' in __import__('sys').argv
lateen=twin or '--caravel' in __import__('sys').argv
stem='latina' if twin else 'caravel' if lateen else 'hull'
data=(root/(stem+'.dat')).read_bytes()
spec=json.loads((root/'rig.json').read_text())
parts=json.loads((root/(stem+'.json')).read_text())
if lateen:
 watch=(root/'watch.dat').read_bytes()
 n=next(i for i,(_,_,_,_,u,_) in enumerate(struct.iter_unpack('<3fI2f',watch)) if int(u)==7)
 parts.append(['Caravel 08 • deck watch',31,len(data)//24,n,-1])
 data+=watch[:n*24]
bones=list(struct.iter_unpack('<16f',(root/('latina.bind' if twin else 'lateen.bind' if lateen else 'crew.bind')).read_bytes()))
assert len(bones)==160
first=bpy.context.scene
scenes=[first] if lateen else [first]+[bpy.data.scenes.new(str(i))for i in range(1,5)]
colors={}
# Per-object palette overrides keep the geometry shared between finishes.
main=[0x1b3c64,0x0d5a5a,0x8f361b,0x75121b,0x122239]
accent=[0xac241a,0x116159,0xc15a12,0x93111a,0x24315e]
def livery_slot(ob,i):
 for slot in ob.material_slots:
  src=slot.material
  k=int(src.name[1:3]);c=int(src.name[4:10],16)
  if k==13 and c in (0x163954,0x932e22):color=main[i] if c==0x163954 else accent[i]
  else:continue
  slot.link='OBJECT'
  slot.material=mat(color,k)

def mat(col,kind):
 key=(col,kind)
 if key not in colors:
  c=bpy.data.materials.new('M%02d-%06x'%(kind,col))
  c.diffuse_color=tuple(((col>>i&255)/255)**2.2 for i in [16,8,0])+(1.,)
  c.roughness=.42 if kind in (2,9) else .78;c.metallic=.68 if kind in (2,9) else .0
  colors[key]=c
 return colors[key]
def material_code(code,u,v):
 k=(code>>24)&15;c=code&0xffffff
 # Archive bare canvas. Insignia are selected at runtime, never baked by refit.
 if k in (7,8):c=0xece0bf
 return mat(c,k)
for idx,s in enumerate(scenes):
 s.name='01 · Caravela de dois mastros' if twin else 'Caravela latina' if lateen else '%02d · %s'%(idx+1,spec['presets'][idx]['name'])
 s.world=bpy.data.worlds.new('Studio');s.world.color=(.12,.17,.22)
 s.render.resolution_x=1600;s.render.resolution_y=1000
 s.render.engine='BLENDER_WORKBENCH'
 s.display.shading.color_type='MATERIAL'
 s.display.shading.show_cavity=True
 s.display.shading.cavity_type='WORLD'
for tag,bits,start,count,gun in parts:
 targets=[s for i,s in enumerate(scenes) if bits&(1<<i) and gun in (-1,spec['presets'][i]['gun'])]
 if twin and tag.startswith(('Ports ','Armor ')):targets=[]
 verts=[];faces=[];uv=[];ids=[];index={};palette={}
 for j in range(start,start+count,3):
  tri=[]; tex=[]
  for k in range(3):
   x,y,z,c,u,v=struct.unpack_from('<3fI2f',data,(j+k)*24)
   if c>>28>=13:
    actor=int(u);jointIndex=actor*20+round((u-actor)*32)
    bone=bones[jointIndex]
    x,y,z=[x*bone[axis]+y*bone[4+axis]+z*bone[8+axis]+bone[12+axis] for axis in range(3)]
    u,v=0.,0.
    c=c&0xffffff
   p=(round(x,5),round(-z,5),round(y,5))
   if p not in index:index[p]=len(verts);verts.append(p)
   tri.append(index[p]);tex.append((u,v))
  if len(set(tri))!=3:continue
  faces.append(tri);uv.extend([(u,1-v)for u,v in tex])
  ma=material_code(c,sum(i[0] for i in tex)/3,sum(i[1] for i in tex)/3)
  ids.append(palette.setdefault(ma,len(palette)))
 mesh=bpy.data.meshes.new(tag);mesh.from_pydata(verts,[],faces);mesh.update()
 for ma in palette:mesh.materials.append(ma)
 mesh.polygons.foreach_set('material_index',ids)
 layer=mesh.uv_layers.new(name='Canvas')
 layer.data.foreach_set('uv',[f for tc in uv for f in tc])
 mesh.validate();mesh.update()
 ob=bpy.data.objects.new(tag,mesh)
 ob['preset_mask']=bits;ob['gun_type']=gun
 if not targets:
  spare=bpy.data.collections.get('Unused gun options') or bpy.data.collections.new('Unused gun options')
  spare.use_fake_user=True;spare.objects.link(ob)
 for j,s in enumerate(targets):
  if tag.startswith(('12 Crown','13 Painted','Square ','Rig ','Ports ')):
   copy=ob.copy() if j else ob
   if j:
    for slot in copy.material_slots:slot.link='DATA'
   livery_slot(copy,scenes.index(s))
  else:copy=ob
  s.collection.objects.link(copy)
cam=bpy.data.cameras.new('Review');cam.type='ORTHO';cam.ortho_scale=76
o=bpy.data.objects.new('Review',cam);o.location=(34,-73,44)
o.rotation_euler=(Vector((1,0,16))-o.location).to_track_quat('-Z','Y').to_euler()
for s in scenes:
 s.collection.objects.link(o);s.camera=o
 print(s.name, len(s.objects),'objects')
for space in (area.spaces.active for screen in bpy.data.screens for area in screen.areas if area.type=='VIEW_3D'):
 space.region_3d.view_location=(1,0,16)
 space.region_3d.view_distance=52
 space.region_3d.view_rotation=o.rotation_euler.to_quaternion()
 space.clip_end=1000;space.shading.color_type='MATERIAL';space.shading.show_cavity=True
bpy.context.window.scene=first
bpy.ops.wm.save_as_mainfile(filepath=str(root/('Latina_01.blend' if twin else 'Caravela.blend' if lateen else 'Galeon_06.blend')),compress=True)
