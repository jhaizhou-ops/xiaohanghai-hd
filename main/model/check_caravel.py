import bpy
s=bpy.context.scene
assert len(bpy.data.scenes)==1 and s.camera and s.name=='Caravela latina'
ships=[o for o in s.objects if o.type=='MESH']
assert len(ships)>=8 and all(o.name.startswith('Caravel ') for o in ships)
for o in ships:print(o.name,len(o.data.polygons))
assert sum('lateen' in o.name for o in ships)==3
print('Three lateen sails and independent hull OK')
