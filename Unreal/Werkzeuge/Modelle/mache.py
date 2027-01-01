"""Baut alle Modelle und schreibt sie als GLB. Aufruf: python mache.py ZIEL [name ...] [--bild datei.png]"""
import json, os, sys, math, zlib
import bpy
from teile import Netz, STOFFE
from bauten import BAU
arg = sys.argv[1:]; bild = None
if '--bild' in arg: i = arg.index('--bild'); bild = arg[i + 1]; del arg[i:i + 2]
ziel = arg[0]; namen = arg[1:] or list(BAU); os.makedirs(ziel, exist_ok=True); bpy.ops.wm.read_factory_settings(use_empty=True); teile = {}; zahl = {}
for name in namen:
    n = Netz(zlib.crc32(name.encode()) % 9999 + 1); t = BAU[name](n); liste = [(name, n)]
    if isinstance(t, dict):
        for k, (m, p) in t.items(): liste.append((name + '__' + k, m)); teile[name + '__' + k] = p
    for k, m in liste:
        o = m.mesh(k); zahl[k] = len(m.f)
        if not bild:
            bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o; bpy.ops.export_scene.gltf(filepath=os.path.join(ziel, k + '.glb'), export_format='GLB', use_selection=True, export_yup=True, export_vertex_color='ACTIVE', export_all_vertex_colors=True, export_tangents=False)
        elif k in teile: o.location = teile[k]
if not bild: json.dump(teile, open(os.path.join(ziel, 'teile.json'), 'w'), indent=1)
print(sum(zahl.values()), 'Flächen', max(zahl.items(), key=lambda x: x[1]))
if bild: import vorschau; vorschau.zeige(bild, namen)
