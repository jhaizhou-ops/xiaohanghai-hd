import bpy
scenes=sorted(bpy.data.scenes,key=lambda s:s.name)
assert len(scenes)==5
for s in scenes:
 assert s.camera and s.objects.get('01 Hull • oak strakes')
 print(s.name, len(s.objects),'objects',sum(len(o.data.polygons)for o in s.objects if o.type=='MESH'),'triangles')
assert all(s.objects['01 Hull • oak strakes'].data==scenes[0].objects['01 Hull • oak strakes'].data for s in scenes)
print('5 scenes, 1 hull')

crew=scenes[0].objects['11 Watch on deck']
box=crew.bound_box
assert min(v[2] for v in box)>4 and max(v[2] for v in box)>14
print("Crew in deck coordinates",list(box[0]),list(box[6]))
tints=[]
for scene in scenes:
 gallery=next(o for o in scene.objects if o.name.startswith('12 Crown'))
 assert gallery.data==next(o for o in scenes[0].objects if o.name.startswith('12 Crown')).data
 tints.append(tuple(s.material.name for s in gallery.material_slots))
assert len(set(tints))==5
print('Five distinct gallery finishes on shared mesh')
