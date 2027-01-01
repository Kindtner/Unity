# Importiert Modelle, Boeden und Gebaeude nach /Game. Mehrfach startbar, hoert nach 7 Minuten von selbst auf.
import os, time
import unreal

START = time.time()
PROJEKT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
QUELLEN = os.path.join(PROJEKT, 'Quellen')
LIB = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
bericht, offen = [], 0


def importiere(datei, ziel):
    t = unreal.AssetImportTask()
    for k, v in dict(filename=datei, destination_path=ziel, automated=True, replace_existing=True, save=True).items():
        t.set_editor_property(k, v)
    TOOLS.import_asset_tasks([t])
    return [str(p) for p in t.get_editor_property('imported_object_paths')]


def netze(ziel, melden):
    for pfad in LIB.list_assets(ziel):
        netz = LIB.load_asset(pfad)
        if not isinstance(netz, unreal.StaticMesh):
            continue
        n = netz.get_editor_property('nanite_settings')
        n.enabled = True
        netz.set_editor_property('nanite_settings', n)
        LIB.save_loaded_asset(netz)
        if melden:
            g = netz.get_bounding_box()
            bericht.append('%s | %.0f %.0f %.0f bis %.0f %.0f %.0f cm | %s' % (pfad.split('.')[0], g.min.x, g.min.y, g.min.z, g.max.x, g.max.y, g.max.z, ' '.join(str(m.get_editor_property('material_slot_name')) for m in netz.static_materials)))


def bild(pfad, ordner, name, art):
    importiere(pfad, ordner)
    alt = ordner + '/' + os.path.splitext(os.path.basename(pfad))[0]
    if alt != ordner + '/' + name and LIB.does_asset_exist(alt):
        LIB.rename_asset(alt, ordner + '/' + name)
    tex = LIB.load_asset(ordner + '/' + name)
    if tex:
        tex.set_editor_property('srgb', art == 'farbe')
        if art == 'normal':
            tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP)
        elif art != 'farbe':
            tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS)
        LIB.save_loaded_asset(tex)
        bericht.append(name)


def voll():
    global offen
    if time.time() - START > 420:
        offen += 1
        return True
    return False


modelle = os.path.join(QUELLEN, 'Modelle')
for name in sorted(os.listdir(modelle)):
    ziel = '/Game/Natur/' + name
    if not (LIB.does_directory_exist(ziel) and LIB.list_assets(ziel)) and not voll():
        importiere(os.path.join(modelle, name, name + '.gltf'), ziel)
        netze(ziel, True)
    for d in sorted(os.listdir(os.path.join(modelle, name))):
        n = os.path.splitext(d)[0]
        if d.startswith('durchsicht_') and not LIB.does_asset_exist(ziel + '/' + n) and not voll():
            bild(os.path.join(modelle, name, d), ziel, n, 'maske')

boeden = os.path.join(QUELLEN, 'Boeden')
for d in sorted(os.listdir(boeden)):
    name = os.path.splitext(d)[0]
    if not LIB.does_asset_exist('/Game/Natur/Boeden/T_' + name) and not voll():
        bild(os.path.join(boeden, d), '/Game/Natur/Boeden', 'T_' + name, name.rsplit('_', 1)[1])

bauten = os.path.join(PROJEKT, 'Modelle')
if os.path.isdir(bauten):
    for d in sorted(os.listdir(bauten)):
        name = os.path.splitext(d)[0]
        if d.endswith('.glb') and not (LIB.does_directory_exist('/Game/Bauten/' + name) and LIB.list_assets('/Game/Bauten/' + name)) and not voll():
            importiere(os.path.join(bauten, d), '/Game/Bauten/' + name)
            netze('/Game/Bauten/' + name, True)

bericht.append('offen: %d, Dauer %.0f s' % (offen, time.time() - START))
with open(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'import.txt'), 'a', encoding='utf-8') as f:
    f.write('\n'.join(bericht) + '\n')
