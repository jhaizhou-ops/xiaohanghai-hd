import bpy
s=bpy.context.scene
assert s.camera and len(bpy.data.scenes)==1
parts=[o.name for o in s.objects if o.type=='MESH']
print(parts)
assert sum('lateen' in p for p in parts)==2
assert any('deck watch' in p for p in parts)
assert all(p.startswith('Caravel ') for p in parts)
assert all(p in bpy.data.objects for p in ('Armor 1','Armor 2','Ports 0','Ports 1','Ports 2'))
print('Verified 2 sails, deck watch, standard hull and optional equipment')
