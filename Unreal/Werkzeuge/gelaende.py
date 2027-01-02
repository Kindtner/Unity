# Baut die 64 Gelaendekacheln nach /Game/Welt. Umgebungsvariable GELAENDE=von,anzahl; ohne sie alle, die noch fehlen.
import os, time
import unreal

LIB = unreal.EditorAssetLibrary; stoff = LIB.load_asset('/Game/Stoffe/M_Boden'); start = time.time(); bericht = []
von, anzahl = (int(x) for x in os.environ.get('GELAENDE', '0,64').split(','))
for k in range(von, min(64, von + anzahl)):
    name = '/Game/Welt/SM_Gelaende_%02d' % k
    if not os.environ.get('NEU') and LIB.does_asset_exist(name): continue
    if time.time() - start > 480: bericht.append('OFFEN ab %d' % k); break
    n = unreal.Werkzeug.baue_gelaende(stoff, .5, k, 1); bericht.append('%d: %s nach %.0f s' % (k, 'ok' if n == 1 else 'FEHLER', time.time() - start))
with open(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'gelaende.txt'), 'w', encoding='utf-8') as d: d.write('\n'.join(bericht) + '\n')
