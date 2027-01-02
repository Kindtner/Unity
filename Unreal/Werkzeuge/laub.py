# Gibt Pflanzen unsere Materialien und laesst Nanite ihr Laub auch in der Ferne erhalten. Mehrfach startbar.
import os, time
import unreal

LIB = unreal.EditorAssetLibrary; START = time.time(); bericht = []; A = unreal.NaniteShapePreservation
bericht.append('Arten: ' + ' '.join(x for x in dir(A) if x.isupper()))
for name in sorted({p.split('/')[3] for p in LIB.list_assets('/Game/Natur') if p.split('/')[3] not in ('Boeden', 'Stoffe')}):
    gras = name.startswith(('grass', 'dandelion', 'celandine')); busch = name.startswith(('shrub', 'fern', 'pine_sapling', 'dry_')); baum = ('tree_0' in name or 'sapling_medium' in name or name.startswith('island_tree') or name == 'tree_small_02') and 'dead' not in name
    for p in LIB.list_assets('/Game/Natur/' + name):
        if time.time() - START > 470: bericht.append('OFFEN ab ' + p); break
        netz = LIB.load_asset(p)
        if not isinstance(netz, unreal.StaticMesh): continue
        neu = False
        for i, m in enumerate(netz.static_materials):
            mi = '/Game/Natur/Stoffe/MI_' + str(m.get_editor_property('material_slot_name')).lower()
            if LIB.does_asset_exist(mi) and m.get_editor_property('material_interface') != LIB.load_asset(mi): netz.set_material(i, LIB.load_asset(mi)); neu = True
        if gras or busch or baum:
            n = netz.get_editor_property('nanite_settings'); will = A.PRESERVE_AREA
            if n.get_editor_property('shape_preservation') != will: n.set_editor_property('shape_preservation', will); n.set_editor_property('enabled', True); netz.set_editor_property('nanite_settings', n); neu = True
        if neu: LIB.save_loaded_asset(netz); bericht.append('%s ok nach %.0f s' % (p.split('.')[-1], time.time() - START))
with open(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'laub.txt'), 'w', encoding='utf-8') as d: d.write('\n'.join(bericht) + '\n')
