# Materialien fuer Menschen, Kleidung, Koepfe, Tiere und die Goetterhand. Danach ein Bericht ueber die Masse der kleinen Modelle.
import os, sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), '..', 'Werkzeuge'))
import stoffe
from stoffe import Stoff, RAUSCH, MP, ME, LIB, B, bericht

# Koerperstellen in der Ruhehaltung. Schulter, Ellbogen, Hand: Gelenke links (x positiv), Mass: Hoehe von Hals, Huefte, Knie, Knoechel
ORT = RAUSCH + '''
  float Strecke(float3 p, float3 a, float3 b, out float t) { float3 d = b - a; t = saturate(dot(p - a, d) / dot(d, d)); return length(p - a - d * t); }
};
Fn f; float3 p = float3(abs(L.x), L.y, L.z); float t1, t2; float d1 = f.Strecke(p, Schulter.xyz, Ellbogen.xyz, t1), d2 = f.Strecke(p, Ellbogen.xyz, Hand.xyz, t2); float3 zurHand = normalize(Hand.xyz - Ellbogen.xyz); float hinter = dot(p - Hand.xyz, zurHand);
float arm = step(Schulter.x + 1.2 - max(0, Schulter.z - 4 - p.z) * .15, p.x) * step(p.z, Schulter.z + 9) * step(Mass.y - 12, p.z); arm = max(arm, step(0, hinter) * step(20, p.x)); float lauf = d1 < d2 ? t1 * .5 : .5 + t2 * .5;
float vorn = smoothstep(-2, 3, L.y), rand = Mass.x - 2.5 + p.x * .35 - vorn * 7 * (1 - saturate(p.x / 7));
// Kleidung: wie viel Stoff liegt hier?
float rumpf = (1 - arm) * step(Mass.y - 16, p.z) * step(p.z, rand), tuch = 0; int art = int(Art + .5);
if (art == 0) tuch = max(rumpf, arm * step(lauf, .30)); else if (art == 1 || art == 6) tuch = (1 - arm) * step(Mass.y - 14, p.z) * step(p.z, Mass.y + 9); else if (art == 2) tuch = max(rumpf, arm * step(lauf, .16)); else if (art == 7) tuch = max(rumpf, arm * step(lauf, .92));
'''


def teile(s):
    return dict(Schulter=s.farbe('Schulter', 16, 0, 145), Ellbogen=s.farbe('Ellbogen', 36, 0, 122), Hand=s.farbe('Hand', 55, 0, 102), Mass=(s.farbe('Mass', 152, 96, 50, 9), 'RGBA'), Art=s.zahl('Art', 0, 5))


def mensch():
    s = Stoff('M_Mensch', blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=False, opacity_mask_clip_value=.5, max_world_position_offset_displacement=14.0)
    lp = s.n('PreSkinnedPosition'); ln = s.n('PreSkinnedNormal'); pi, ni = s.n('VertexInterpolator'), s.n('VertexInterpolator'); ME.connect_material_expressions(lp, '', pi, ''); ME.connect_material_expressions(ln, '', ni, '')
    px, py = s.ab(pi); t = teile(s); c = s.code(ORT + '''
float3 w = abs(Nl); w /= w.x + w.y + w.z; float2 ux = float2(L.y, L.z) / 26, uy = float2(L.x, L.z) / 26; float gewebe = dot(Linnen.SampleGrad(LinnenSampler, ux, Px.yz / 26, Py.yz / 26).rgb * w.x + Linnen.SampleGrad(LinnenSampler, uy, Px.xz / 26, Py.xz / 26).rgb * (w.y + w.z), .33) * 2.5; float r = f.F(L.xz * .16 + L.y * .11), fein = f.F(L.xz * 1.3 + L.y * .9); float T = Zeit;
// Haut: helle bis dunkle Toene, an Knien, Ellbogen und Haenden etwas roeter
float3 haut = lerp(lerp(float3(.56, .33, .21), float3(.36, .19, .105), saturate(Hautton * 2)), float3(.14, .066, .036), saturate(Hautton * 2 - 1)); float rot = arm * (smoothstep(4, 0, abs(lauf - .5) * 30) * .5 + step(0, hinter) * .6) + (1 - arm) * smoothstep(7, 2, abs(p.z - Mass.z)) * .5; haut *= lerp(1, float3(1.12, .90, .84), rot) * lerp(.88, 1.08, r);
float3 c = haut; Rau = .52 + .1 * fein; Met = 0; Licht = 0; Maske = 1;
// Sandalen mit Riemen bis unters Knie, Lederarmschienen
float leder = (1 - arm) * step(p.z, Mass.w - 1.5); leder = max(leder, (1 - arm) * step(p.z, Mass.z - 9) * smoothstep(.72, .86, abs(sin(p.z * .34 + atan2(L.y, p.x - 9) * .8)))); leder = max(leder, arm * step(.72, lauf) * step(lauf, .96) * step(hinter, -1) * (art == 2 || art == 7 ? 0 : step(.5, Schiene)));
c = lerp(c, float3(.13, .062, .028) * lerp(.7, 1.3, fein), leder); Rau = lerp(Rau, .6, leder);
float3 stoff = Kleid.rgb * gewebe * lerp(.80, 1.10, r); float saum = smoothstep(1.6, .8, abs(p.z - Mass.y - 9.5)) * (1 - arm); stoff = lerp(stoff, float3(.16, .08, .035), saum * step(art, 0)); c = lerp(c, stoff, tuch); Rau = lerp(Rau, .92, tuch);
if (art == 1) { float band = step(.5, frac(p.z * .085 + abs(sin(p.x * .35)) * .35)) * (1 - tuch) * (1 - arm) * step(Mass.y, p.z); c = lerp(c, float3(.018, .03, .035), band * .72 * smoothstep(.25, .5, r)); float reif = arm * (smoothstep(.02, .012, abs(lauf - .30)) + smoothstep(.03, .02, abs(lauf - .88))); c = lerp(c, float3(.95, .62, .22), reif); Met = reif; Rau = lerp(Rau, .28, reif); }
if (art == 2) { float panzer = rumpf; float muskel = smoothstep(1.3, .2, abs(L.x)) + smoothstep(1.2, .2, abs(p.z - Mass.x + 24 + p.x * .2)) + smoothstep(.9, .1, abs(p.z - Mass.y - 20)); c = lerp(c, float3(.62, .36, .15) * lerp(1, .62, saturate(muskel) * vorn), panzer); Met = panzer; Rau = lerp(Rau, .30 + .16 * fein, panzer); float bein = (1 - arm) * step(p.z, Mass.z + 3) * step(Mass.w, p.z) * vorn; c = lerp(c, float3(.60, .35, .15), bein); Met = max(Met, bein); Rau = lerp(Rau, .32, bein); }
if (art == 3) { float riss = f.F(L.xz * .07 + L.y * .05); c = lerp(float3(.10, .095, .085), float3(.24, .22, .19), riss) * lerp(.7, 1.2, fein); float moos = smoothstep(.5, .7, r) * smoothstep(0, .6, Nw.z + .3); c = lerp(c, float3(.06, .09, .025), moos); Rau = .9; float glut = smoothstep(.035, .0, abs(r - .47)); Licht = float3(.25, .75, 1) * glut * 1.6 * (1 + .4 * sin(T * 2)); }
if (art == 6) { float2 q = float2(atan2(L.y, L.x) * 5, L.z * .16); float fl = f.R(q * 1.7) * f.R(q * 3.1 + 5); float fell = (1 - arm) * 1 + arm * step(lauf, .9); float3 fe = lerp(float3(.52, .27, .07), float3(.03, .018, .01), smoothstep(.34, .40, fl)); c = lerp(c, fe * lerp(.7, 1.2, fein), saturate(fell)); Rau = lerp(Rau, .85, fell); }
if (art == 4) { float kante = pow(1 - saturate(dot(Nw, Vw)), 2); c = float3(.02, .05, .08); Licht = float3(.22, .62, 1) * (.10 + kante * 1.5) * lerp(.6, 1.2, f.R(float2(L.x * .2, L.z * .12 - T * 1.5))); Maske = .30 + kante * .8 + .25 * f.R(L.xz * .2 + T); }
if (art == 5) { Maske = step(-7, hinter) * step(L.x * Seite, -1); float faser = f.F(L.xz * 2.1 + L.y * 1.7); c = lerp(float3(.60, .36, .23), float3(.50, .25, .15), smoothstep(-3, 14, hinter)) * lerp(.86, 1.08, faser); Rau = .44 + .12 * faser; float kante = pow(1 - saturate(dot(Nw, Vw)), 3); float3 schein = lerp(float3(1, .30, .08), float3(1, .78, .42), saturate(Gesinnung * .5 + .5)); Licht = schein * (kante * .55 + Glanz * (.25 + kante * 1.6)); float ende = smoothstep(-1, -7, hinter); Maske *= step(f.R(L.xz * .9 + T * 2), 1.1 - ende); Licht += schein * ende * 1.4; }
else Maske *= lerp(1, max(arm, step(p.z, Mass.x + 2.5)), KopfWeg);
// Staub an den Beinen, Naesse, Frost
if (art != 5 && art != 4) { c *= lerp(1, .72, smoothstep(40, 4, p.z) * (1 - arm) * r); Rau = lerp(Rau, .34, Naesse * .6 * (1 - Met)); c = lerp(c, lerp(float3(.45, .68, .85), .9, fein), Eis * .85); Rau = lerp(Rau, .18, Eis); Licht += float3(1, .2, .04) * Brand * smoothstep(.5, .7, f.R(L.xz * .3 - float2(0, T * 2))) * 2; }
Licht *= Leucht; return c;''', 3, {'Rau': 1, 'Met': 1, 'Licht': 3, 'Maske': 1}, L=pi, Px=px, Py=py, Nl=ni, Nw=s.n('VertexNormalWS'), Vw=s.n('CameraVectorWS'), Zeit=s.n('Time'), Linnen=s.tex('Linnen', B + 'rough_linen_farbe'), Hautton=s.zahl('Hautton', .3, 0), Kleid=(s.n('VectorParameter', parameter_name='Kleid', default_value=unreal.LinearColor(.5, .4, .3, 1), use_custom_primitive_data=True, primitive_data_index=1), 'RGB'), Eis=s.zahl('Eis', 0, 6), KopfWeg=s.zahl('KopfWeg', 1, 7), Schiene=s.zahl('Schiene', 0, 8), Brand=s.zahl('Brand', 0, 9), Glanz=s.zahl('Glanz', 0), Seite=s.zahl('Seite', 1), Naesse=s.welt('Naesse'), Leucht=s.welt('Leucht'), Gesinnung=s.welt('Gesinnung'), **t)
    w = s.code(ORT + 'float dick = tuch * (art == 2 ? 1.6 : 1.5); if (art == 3) dick = 2 + f.F(L.xz * .12 + L.y * .1) * 7; if (art == 6) dick = 1.3; return Nw * dick;', 3, L=lp, Nw=s.n('VertexNormalWS'), **teile(s)); s.an(MP.MP_WORLD_POSITION_OFFSET, w)
    for was, aus in ((MP.MP_BASE_COLOR, 'return'), (MP.MP_ROUGHNESS, 'Rau'), (MP.MP_METALLIC, 'Met'), (MP.MP_EMISSIVE_COLOR, 'Licht'), (MP.MP_OPACITY_MASK, 'Maske')): s.an(was, c, aus)
    s.an(MP.MP_SPECULAR, s.n('Constant', r=.4)); s.nutzen('SKELETAL_MESH'); s.fertig()


def kopf():
    """Kopf mit Haar. Eckfarbe: rot Haut, gruen Haar, blau Augenweiss; der Rest ist dunkel."""
    s = Stoff('M_Kopf'); lp = s.n('LocalPosition')
    c = s.code(RAUSCH + '''};
Fn f; float3 haut = lerp(lerp(float3(.56, .33, .21), float3(.36, .19, .105), saturate(Hautton * 2)), float3(.14, .066, .036), saturate(Hautton * 2 - 1)); float r = f.F(L.xz * .5 + L.y * .4); float wange = exp(-dot(float2(abs(L.x) - 4.4, L.z + 1.8), float2(abs(L.x) - 4.4, L.z + 1.8)) * .14) * step(0, L.y); haut *= lerp(1, float3(1.16, .84, .78), wange * .6) * lerp(.92, 1.06, r);
float straehne = f.R(float2(atan2(L.y, L.x) * 22, L.z * .25)) * .6 + f.R(float2(atan2(L.y, L.x) * 51, L.z * .5)) * .4; float3 haar = lerp(lerp(float3(.022, .014, .010), float3(.11, .050, .020), saturate(Haarton * 3)), lerp(float3(.30, .17, .06), float3(.42, .40, .37), step(.85, Haarton)), smoothstep(.33, .9, Haarton)) * lerp(.55, 1.5, straehne);
float3 v = V; float g = saturate(v.r + v.g + v.b); float3 c = haut * v.r + haar * v.g + float3(.62, .58, .54) * v.b + float3(.03, .016, .010) * (1 - g); Rau = lerp(.50, .62, v.g); Rau = lerp(Rau, .12, saturate(v.b * 2 + (1 - g) * .8)); Licht = 0; if (Geist > .5) { float k = pow(1 - saturate(dot(Nw, Vw)), 2); c *= .1; Licht = float3(.22, .62, 1) * (.12 + k * 1.4) * Leucht; } c = lerp(c, float3(.62, .78, .88), Eis * .85); return lerp(c, c * .8, Naesse * .5);''', 3, {'Rau': 1, 'Licht': 3}, L=lp, V=s.n('VertexColor'), Nw=s.n('VertexNormalWS'), Vw=s.n('CameraVectorWS'), Hautton=s.zahl('Hautton', .3, 0), Haarton=s.zahl('Haarton', .2, 1), Geist=s.zahl('Geist', 0, 2), Eis=s.zahl('Eis', 0, 3), Naesse=s.welt('Naesse'), Leucht=s.welt('Leucht'))
    s.an(MP.MP_BASE_COLOR, c, 'return'); s.an(MP.MP_ROUGHNESS, c, 'Rau'); s.an(MP.MP_EMISSIVE_COLOR, c, 'Licht'); s.an(MP.MP_SPECULAR, s.n('Constant', r=.42)); s.fertig()


def kleid():
    """Rock, Kleid und Umhang. Die Beine druecken den Stoff vor sich her: eigene Daten 4-7 = Knie links/rechts, Fuss links/rechts (cm nach vorn)."""
    s = Stoff('M_Kleid', two_sided=True, max_world_position_offset_displacement=60.0); lp = s.n('LocalPosition'); uv = s.n('TextureCoordinate'); ux, uy = s.ab(uv)
    c = s.code(RAUSCH + '''};
Fn f; float gewebe = dot(Linnen.SampleGrad(LinnenSampler, UV * float2(5, 4), Ux * float2(5, 4), Uy * float2(5, 4)).rgb, .33) * 2.5; float r = f.F(L.xz * .11 + L.y * .1); float3 c = Kleid.rgb * gewebe * lerp(.78, 1.10, r) * lerp(.72, 1, V.r); float borte = smoothstep(.90, .915, UV.y) * smoothstep(.985, .97, UV.y); float muster = step(.5, frac(UV.x * 26 + step(.5, frac(UV.y * 24)) * .5)); c = lerp(c, Kleid2.rgb * gewebe * lerp(.6, 1, muster), borte); c *= lerp(1, .72, smoothstep(.75, 1, UV.y) * r); c = lerp(c, float3(.62, .78, .88), Eis * .8); Licht = 0; if (Geist > .5) { c *= .05; Licht = float3(.22, .62, 1) * .22 * Leucht; } return c * lerp(1, .7, Naesse);''', 3, {'Licht': 3}, L=lp, UV=uv, Ux=ux, Uy=uy, V=s.n('VertexColor'), Linnen=s.tex('Linnen', B + 'rough_linen_farbe'), Kleid=(s.n('VectorParameter', parameter_name='Kleid', default_value=unreal.LinearColor(.5, .4, .3, 1), use_custom_primitive_data=True, primitive_data_index=0), 'RGB'), Kleid2=(s.n('VectorParameter', parameter_name='Kleid2', default_value=unreal.LinearColor(.4, .1, .05, 1), use_custom_primitive_data=True, primitive_data_index=8), 'RGB'), Eis=s.zahl('Eis', 0, 12), Geist=s.zahl('Geist', 0, 13), Naesse=s.welt('Naesse'), Leucht=s.welt('Leucht'))
    o = s.code('''float tief = max(0, -L.z), seite = saturate(.5 + L.x / 15), vorn = saturate(.5 + L.y / 13); float knie = lerp(KR, KL, seite), fuss = lerp(FR, FL, seite); float aus = tief < 44 ? knie * tief / 44 : lerp(knie, fuss, saturate((tief - 44) / 40)); float y = aus > 0 ? aus * vorn : aus * (1 - vorn); float flatter = sin(T * 3.1 + L.x * .09 + Zufall * 30) * .9 + sin(T * 4.7 + L.y * .13) * .6; return float3(flatter * .5, y + flatter, abs(y) * .10) * smoothstep(0, 22, tief);''', 3, L=lp, T=s.n('Time'), Zufall=s.n('PerInstanceRandom'), KL=s.zahl('KL', 0, 4), KR=s.zahl('KR', 0, 5), FL=s.zahl('FL', 0, 6), FR=s.zahl('FR', 0, 7))
    wo = s.n('Transform', transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD); ME.connect_material_expressions(o, '', wo, ''); s.an(MP.MP_WORLD_POSITION_OFFSET, wo)
    s.an(MP.MP_BASE_COLOR, c, 'return'); s.an(MP.MP_EMISSIVE_COLOR, c, 'Licht'); s.an(MP.MP_ROUGHNESS, s.n('Constant', r=.93)); s.an(MP.MP_SPECULAR, s.n('Constant', r=.2)); s.fertig()


def tier():
    """Fell und Federn: Eckfarbe ist die Grundfarbe, feine Striche folgen dem Koerper."""
    s = Stoff('M_Tier', two_sided=True, max_world_position_offset_displacement=60.0); lp = s.n('LocalPosition')
    c = s.code(RAUSCH + '''};
Fn f; float3 v = lerp(V / 12.92, pow((V + .055) / 1.055, 2.4), step(.04045, V)); float a = f.R(float2(UV.x * 150, UV.y * 26)) * .6 + f.R(float2(UV.x * 330, UV.y * 47)) * .4, r = f.F(L.xy * .05 + L.z * .06); float3 c = v * lerp(.55, 1.45, a) * lerp(.80, 1.14, r); Rau = lerp(.86, .5, Naesse * .6); float s = saturate(Schnee - .4) * smoothstep(.6, .9, N.z) * .6; c = lerp(c, Gut > 0 ? c * lerp(1, float3(1.25, 1.12, .9), Gut) : c * lerp(1, float3(.42, .30, .32), -Gut), .8); return lerp(c, .8, s);''', 3, {'Rau': 1}, L=lp, V=s.n('VertexColor'), UV=s.n('TextureCoordinate'), N=s.n('VertexNormalWS'), Gut=s.zahl('Gut', 0, 0), Schnee=s.welt('Schnee'), Naesse=s.welt('Naesse'))
    s.an(MP.MP_BASE_COLOR, c, 'return'); s.an(MP.MP_ROUGHNESS, c, 'Rau'); s.an(MP.MP_SPECULAR, s.n('Constant', r=.25)); s.nutzen('INSTANCED_STATIC_MESHES'); s.fertig()


def vorschau():
    """Schimmer ueber dem Gebaeude, das gerade geplant wird. Gut: 1 gruen, 0 rot."""
    s = Stoff('M_Vorschau', blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
    c = s.code('float k = pow(1 - saturate(abs(dot(normalize(N), normalize(V)))), 2); Deckung = .30 + .45 * k + .06 * sin(T * 4); return lerp(float3(1, .10, .04), float3(.20, .95, .35), Gut) * (.35 + k) * Leucht;', 3, {'Deckung': 1}, N=s.n('VertexNormalWS'), V=s.n('CameraVectorWS'), T=s.n('Time'), Gut=s.zahl('Gut', 1), Leucht=s.welt('Leucht'))
    s.an(MP.MP_EMISSIVE_COLOR, c, 'return'); s.an(MP.MP_OPACITY, c, 'Deckung'); s.nutzen('NANITE'); s.fertig()


stoffe.sammlung()
for fn in (mensch, kopf, kleid, tier, vorschau):
    try: fn()
    except Exception:
        import traceback
        bericht.append('FEHLER %s: %s' % (fn.__name__, traceback.format_exc()))
for name in ('axt', 'hammer', 'spitzhacke', 'sichel', 'speer', 'schwert', 'keule', 'bogen', 'pfeil', 'helm', 'schildrund', 'federschmuck', 'korb', 'holzlast', 'erzlast', 'belagerer', 'belagerer__arm'):
    m = unreal.load_asset('/Game/Bauten/%s/%s/StaticMeshes/%s' % (name, name, name)) or unreal.load_asset('/Game/Bauten/%s/%s/StaticMeshes/%s' % (name.split('__')[0], name.split('__')[0], name)) if LIB.does_directory_exist('/Game/Bauten/' + name) or '__' in name else None
    if not m: bericht.append(name + ' fehlt'); continue
    b = m.get_bounding_box(); bericht.append('%s von (%.0f %.0f %.0f) bis (%.0f %.0f %.0f) %s' % (name, b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z, ','.join(str(x.get_editor_property('material_slot_name')) for x in m.static_materials)))
with open(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'figuren.txt'), 'w', encoding='utf-8') as d: d.write('\n'.join(bericht) + '\n')
