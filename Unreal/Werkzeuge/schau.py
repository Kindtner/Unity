# Sieht sich Koerper, Gesicht und Animationen an und schreibt einen Bericht.
import os, traceback
import unreal

LIB = unreal.EditorAssetLibrary; bericht = []


def zeige(pfad):
    m = unreal.load_asset(pfad)
    if not m: bericht.append('FEHLT ' + pfad); return
    b = m.get_bounds(); bericht.append('%s | %s | Skelett %s | Groesse %s' % (pfad, type(m).__name__, m.get_editor_property('skeleton').get_path_name() if m.get_editor_property('skeleton') else '-', b.box_extent))
    bericht.append('  Stoffe: ' + ' | '.join('%s=%s' % (x.get_editor_property('material_slot_name'), x.get_editor_property('material_interface').get_path_name() if x.get_editor_property('material_interface') else '-') for x in m.get_editor_property('materials')))
    sub = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
    n = sub.get_lod_count(m); bericht.append('  LODs %d, Ecken %s' % (n, [sub.get_num_verts(m, i) for i in range(n)]))
    try:
        d = unreal.DynamicMesh(); o = unreal.GeometryScriptCopyMeshFromAssetOptions(); l = unreal.GeometryScriptMeshReadLOD()
        r = unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(m, d, o, l); bericht.append('  Netz: %d Dreiecke' % d.get_triangle_count())
        k = unreal.GeometryScript_Bones.get_all_bones_info(d); k = k[-1] if isinstance(k, tuple) else k; bericht.append('  Knochen %d: %s' % (len(k), ' '.join(str(x.get_editor_property('name')) for x in k)[:3500]))
    except Exception: bericht.append('  ' + traceback.format_exc())


for p in ('/MetaHumanCharacter/Body/IdentityTemplate/SKM_Body', '/MetaHumanCharacter/Face/SKM_Face', '/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple', '/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'):
    try: zeige(p)
    except Exception: bericht.append(p + ': ' + traceback.format_exc())
for p in LIB.list_assets('/Game/Characters/Mannequins/Anims'):
    a = unreal.load_asset(p)
    if isinstance(a, unreal.AnimSequence): bericht.append('%s %.2f s' % (p.split('.')[-1], a.get_play_length()))
bericht.append('Bilder MetaHuman: ' + ' '.join(p.split('/')[-1].split('.')[0] for p in LIB.list_assets('/MetaHumanCharacter', recursive=True) if '/T_' in p)[:6000])
bericht.append('Netze MetaHuman: ' + ' '.join(p for p in LIB.list_assets('/MetaHumanCharacter', recursive=True) if '/SKM_' in p or '/SM_' in p or 'Groom' in p or 'Hair' in p)[:6000])
with open(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'schau.txt'), 'w', encoding='utf-8') as d: d.write('\n'.join(bericht) + '\n')
