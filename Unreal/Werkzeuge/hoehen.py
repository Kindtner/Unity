# Setzt neue Hoehen in die vorhandenen Gelaendekacheln ein, ohne den Editor neu zu bauen.
# Vorher das Spiel mit -Hoehen starten, es schreibt Saved/hoehen.raw (2403 x 2403 Werte, alle 50 cm, ein Punkt Rand).
# Umgebungsvariablen: HOEHEN = Pfad der Datei, KACHEL = von,anzahl. Braucht -EnablePlugins=GeometryScripting.
import array, math, os, time
import unreal

LIB = unreal.EditorAssetLibrary; start = time.time(); bericht = []; N = 2403; S = .5
with open(os.environ['HOEHEN'], 'rb') as d: H = array.array('f'); H.frombytes(d.read())
assert len(H) == N * N
von, anzahl = (int(x) for x in os.environ.get('KACHEL', '0,64').split(','))
AS, MQ, ME, NO, LI = unreal.GeometryScript_AssetUtils, unreal.GeometryScript_MeshQueries, unreal.GeometryScript_MeshEdits, unreal.GeometryScript_Normals, unreal.GeometryScript_List


def kachel(k):
    mesh = LIB.load_asset('/Game/Welt/SM_Gelaende_%02d' % k); netz = unreal.DynamicMesh(); i0, j0 = (k % 8) * 300 + 1, (k // 8) * 300 + 1
    AS.copy_mesh_from_static_mesh(mesh, netz, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    liste = MQ.get_all_vertex_positions(netz, False); liste = next(x for x in (liste if isinstance(liste, tuple) else (liste,)) if isinstance(x, unreal.GeometryScriptVectorList))
    P = LI.convert_vector_list_to_array(liste); neu, nor, gross = [], [], 0.0
    for p in P:
        j, i = j0 + int(round(p.x / 50)), i0 + int(round(p.y / 50)); q = j * N + i; h = H[q] * 100; gross = max(gross, abs(h - p.z)); neu.append(unreal.Vector(p.x, p.y, h))
        a, b = H[q - N] - H[q + N], H[q - 1] - H[q + 1]; l = math.sqrt(a * a + b * b + 4 * S * S); nor.append(unreal.Vector(a / l, b / l, 2 * S / l))
    if gross < 1: return '%d: unveraendert' % k
    ME.set_all_mesh_vertex_positions(netz, LI.convert_array_to_vector_list(neu)); NO.set_mesh_per_vertex_normals(netz, LI.convert_array_to_vector_list(nor))
    o = unreal.GeometryScriptCopyMeshToAssetOptions(); o.set_editor_property('enable_recompute_normals', False); o.set_editor_property('enable_recompute_tangents', False); o.set_editor_property('replace_materials', False); o.set_editor_property('emit_transaction', False)
    AS.copy_mesh_to_static_mesh(netz, mesh, o, unreal.GeometryScriptMeshWriteLOD())
    return '%d: %d Punkte, groesste Aenderung %.1f m, Nanite %s, gespeichert %s' % (k, len(P), gross / 100, mesh.get_editor_property('nanite_settings').enabled, LIB.save_loaded_asset(mesh))


for k in range(von, min(64, von + anzahl)):
    if time.time() - start > 480: bericht.append('OFFEN ab %d' % k); break
    try: bericht.append(kachel(k) + ', nach %.0f s' % (time.time() - start))
    except Exception:
        import traceback
        bericht.append('FEHLER %d: %s' % (k, traceback.format_exc())); break
with open(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'hoehen.txt'), 'w', encoding='utf-8') as d: d.write('\n'.join(bericht) + '\n')
