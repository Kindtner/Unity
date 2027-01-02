# Baut alle Materialien des Spiels nach /Game/Stoffe. Aufruf: alles oder einzelne Namen ueber die Umgebungsvariable STOFFE.
import os, time
import unreal

LIB, ME, MP = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary, unreal.MaterialProperty
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
PFAD = '/Game/Stoffe'
NUR = [s for s in os.environ.get('STOFFE', '').split(',') if s]
AUS = {1: unreal.CustomMaterialOutputType.CMOT_FLOAT1, 2: unreal.CustomMaterialOutputType.CMOT_FLOAT2, 3: unreal.CustomMaterialOutputType.CMOT_FLOAT3, 4: unreal.CustomMaterialOutputType.CMOT_FLOAT4}
WEISS, NORMAL = '/Engine/EngineResources/WhiteSquareTexture', '/Engine/EngineMaterials/DefaultNormal'
bericht, START = [], time.time()


def ex(name): return getattr(unreal, 'MaterialExpression' + name)


class Stoff:
    def __init__(self, name, **eig):
        pfad = PFAD + '/' + name
        self.m = LIB.load_asset(pfad) if LIB.does_asset_exist(pfad) else TOOLS.create_asset(name, PFAD, unreal.Material, unreal.MaterialFactoryNew())
        ME.delete_all_material_expressions(self.m)
        for k, v in eig.items():
            try: self.m.set_editor_property(k, v)
            except Exception as e: bericht.append('%s: Eigenschaft %s: %s' % (name, k, e))
        self.name, self.x = name, -300

    def n(self, art, **eig):
        self.x -= 40
        e = ME.create_material_expression(self.m, ex(art), self.x, (self.x * 7) % 900)
        for k, v in eig.items(): e.set_editor_property(k, v)
        return e

    def zahl(self, name, w, prim=None):
        e = self.n('ScalarParameter', parameter_name=name, default_value=w)
        if prim is not None:
            e.set_editor_property('use_custom_primitive_data', True); e.set_editor_property('primitive_data_index', prim)
        return e

    def farbe(self, name, r, g, b, a=1): return self.n('VectorParameter', parameter_name=name, default_value=unreal.LinearColor(r, g, b, a))
    def welt(self, name): return self.n('CollectionParameter', collection=LIB.load_asset(PFAD + '/MPC_Welt'), parameter_name=name)

    def tex(self, name, pfad, art='farbe'):
        t = LIB.load_asset(pfad)
        if not t: raise Exception('Textur fehlt: ' + pfad)
        typ = {'farbe': 'SAMPLERTYPE_COLOR', 'normal': 'SAMPLERTYPE_NORMAL', 'maske': 'SAMPLERTYPE_MASKS', 'linear': 'SAMPLERTYPE_LINEAR_COLOR', 'grau': 'SAMPLERTYPE_GRAYSCALE', 'lgrau': 'SAMPLERTYPE_LINEAR_GRAYSCALE'}[art]
        return self.n('TextureObjectParameter', parameter_name=name, texture=t, sampler_type=getattr(unreal.MaterialSamplerType, typ))

    def code(self, text, aus, mehr=None, **ein):
        """Knoten mit eigenem HLSL. ein: Name -> Knoten oder (Knoten, Ausgang)."""
        c = self.n('Custom', code=text, output_type=AUS[aus], description=self.name); liste = []
        for k in ein:
            i = unreal.CustomInput(); i.set_editor_property('input_name', k); liste.append(i)
        c.set_editor_property('inputs', liste)
        if mehr:
            l = []
            for k, z in mehr.items():
                o = unreal.CustomOutput(); o.set_editor_property('output_name', k); o.set_editor_property('output_type', AUS[z]); l.append(o)
            c.set_editor_property('additional_outputs', l)
        for k, v in ein.items():
            q, a = v if isinstance(v, tuple) else (v, '')
            if not ME.connect_material_expressions(q, a, c, k): bericht.append('%s: %s nicht verbunden' % (self.name, k))
        return c

    def ort(self, ohne=True):
        p = self.n('WorldPosition')
        if ohne: p.set_editor_property('world_position_shader_offset', unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
        t = self.n('TruncateLWC'); ME.connect_material_expressions(p, '', t, ''); return t

    def ab(self, e, aus=''):
        """Ableitungen nach Bildschirm X und Y."""
        a, b = self.n('DDX'), self.n('DDY'); ME.connect_material_expressions(e, aus, a, ''); ME.connect_material_expressions(e, aus, b, ''); return a, b

    def an(self, was, e, aus=''):
        if not ME.connect_material_property(e, aus, was): bericht.append('%s: %s nicht verbunden' % (self.name, was))

    def nutzen(self, *arten):
        for a in arten: ME.set_base_material_usage(self.m, getattr(unreal.MaterialUsage, 'MATUSAGE_' + a), True)

    def fertig(self):
        ME.layout_material_expressions(self.m); f = ME.recompile_material(self.m); LIB.save_loaded_asset(self.m); bericht.append('%s: %s' % (self.name, '; '.join(str(x) for x in f) if f else 'ok'))


def sammlung():
    """Werte, die fuer die ganze Welt gelten."""
    pfad = PFAD + '/MPC_Welt'
    c = LIB.load_asset(pfad) if LIB.does_asset_exist(pfad) else TOOLS.create_asset('MPC_Welt', PFAD, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    hat_s, hat_v = {str(p.get_editor_property('parameter_name')) for p in c.get_editor_property('scalar_parameters')}, {str(p.get_editor_property('parameter_name')) for p in c.get_editor_property('vector_parameters')}
    s, v = list(c.get_editor_property('scalar_parameters')), list(c.get_editor_property('vector_parameters'))
    for k, w in {'Schnee': 0, 'Naesse': 0, 'Regen': 0, 'Nacht': 0, 'Grenze': .25, 'Gesinnung': 0, 'Leucht': 1}.items():
        if k not in hat_s: p = unreal.CollectionScalarParameter(); p.set_editor_property('parameter_name', k); p.set_editor_property('default_value', w); s.append(p)
    for k, w in {'Wind': (.8, .6, .5, 0), 'Jahreszeit': (0, 1, 0, 0), 'Hand': (0, 0, -9999, 0)}.items():  # Wind: Richtung x/y, Staerke
        if k not in hat_v: p = unreal.CollectionVectorParameter(); p.set_editor_property('parameter_name', k); p.set_editor_property('default_value', unreal.LinearColor(*w)); v.append(p)
    c.set_editor_property('scalar_parameters', s); c.set_editor_property('vector_parameters', v); LIB.save_loaded_asset(c)


B = '/Game/Natur/Boeden/T_'

RAUSCH = '''
struct Fn {
  float H(float2 p) { p = frac(p * float2(.1031, .1030)); p += dot(p, p.yx + 33.33); return frac((p.x + p.y) * p.x * 7.13); }
  float R(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); return lerp(lerp(H(i), H(i + float2(1, 0)), f.x), lerp(H(i + float2(0, 1)), H(i + 1), f.x), f.y); }
  float F(float2 p) { return R(p) * .5 + R(p * 2.03 + 7.1) * .25 + R(p * 4.1 + 3.7) * .15 + R(p * 8.3 + 1.9) * .1; }
'''


def boden():
    s = Stoff('M_Boden', fully_rough=False, tangent_space_normal=False); p = s.ort(); dx, dy = s.ab(p); vc = s.n('VertexColor'); ein = dict(P=p, Px=dx, Py=dy, N=s.n('VertexNormalWS'), V=vc, VA=(vc, 'A'), Schnee=s.welt('Schnee'), Naesse=s.welt('Naesse'), Zeit4=s.welt('Jahreszeit'), Grenze=s.welt('Grenze'), Hand=s.welt('Hand'), T=s.n('Time'), Leucht=s.welt('Leucht'), Blick=s.n('CameraPositionWS'))
    for k, t in dict(Gras='aerial_grass_rock', Wald='forrest_ground_01', Erde='brown_mud_leaves_01', Sand='coast_sand_01', Kies='gravelly_sand', Fels='rock_face_03', Firn='snow_02').items():
        ein[k + 'C'] = s.tex(k + 'C', B + t + '_farbe'); ein[k + 'N'] = s.tex(k + 'N', B + t + '_normal', 'normal'); ein[k + 'A'] = s.tex(k + 'A', B + t + '_arm', 'maske')
    ein['Karte'] = s.tex('Karte', '/Engine/EngineResources/Black', 'farbe')
    b = ein.pop('Blick'); t = s.n('TruncateLWC'); ME.connect_material_expressions(b, '', t, ''); ein['Blick'] = t
    c = s.code(RAUSCH + '''
  // Eine Bodenart in zwei Groessen: nah scharf, fern ohne sichtbare Wiederholung.
  void Lage(Texture2D C, Texture2D N, Texture2D A, SamplerState S, float2 uv, float2 a, float2 b, float fern, out float3 c, out float2 n, out float3 m) {
    float2 uw = float2(uv.x * .77 - uv.y * .64, uv.x * .64 + uv.y * .77) * .23 + .37, aw = float2(a.x * .77 - a.y * .64, a.x * .64 + a.y * .77) * .23, bw = float2(b.x * .77 - b.y * .64, b.x * .64 + b.y * .77) * .23;
    c = lerp(C.SampleGrad(S, uv, a, b).rgb, C.SampleGrad(S, uw, aw, bw).rgb, fern); n = (N.SampleGrad(S, uv, a, b).rg * 2 - 1) * (1 - fern * .5); m = lerp(A.SampleGrad(S, uv, a, b).rgb, A.SampleGrad(S, uw, aw, bw).rgb, fern); }
  float Mix(float w, float hoch) { return smoothstep(.34, .66, w + (hoch - .5) * 2.4 * w * (1 - w)); }
};
Fn f; SamplerState S = GrasCSampler; float3 m = P * .01, n0 = normalize(N); float2 u = m.xy, ua = Px.xy * .01, ub = Py.xy * .01; float weit = length(Blick - P) * .01, fern = .10 + .70 * smoothstep(12, 150, weit);
float gross = f.F(u * .011), mittel = f.F(u * .07 + 31), fein = f.R(u * .9); float4 k = Karte.SampleLevel(KarteSampler, (u + 600) / 1200, 0);
// Der Editor speichert Eckfarben sRGB-verschluesselt, hier wieder entschluesseln
float3 art = lerp(V / 12.92, pow((V + .055) / 1.055, 2.4), step(.04045, V)); float wald = art.r, fels = art.g, ufer = art.b, acker = max(VA, k.r * (.75 + .5 * (mittel - .45))); float3 c, c2, a, a2; float2 n, n2;
// Gras, je nach Jahreszeit
Lage0: f.Lage(GrasC, GrasN, GrasA, S, u / 7.5, ua / 7.5, ub / 7.5, fern, c, n, a);
float l = dot(c, float3(.3, .6, .1)); float3 ton = Zeit4.r * float3(.58, .88, .30) + Zeit4.g * float3(.66, .78, .32) + Zeit4.b * float3(.98, .76, .34) + Zeit4.a * float3(.80, .74, .48); c = lerp(c * .62, l * ton * .88, .74) * lerp(.72, 1.22, gross) * lerp(float3(1.1, 1.0, .8), float3(.9, 1.03, .95), mittel);
// trockene, lichte Flecken
if (1) { float w = f.Mix(saturate((mittel - .50) * 3.4) * .8, l * 2); if (w > .01) { f.Lage(ErdeC, ErdeN, ErdeA, S, u / 5, ua / 5, ub / 5, fern, c2, n2, a2); c2 = lerp(c2, dot(c2, .33) * float3(1.16, .98, .76), .68) * .52; c = lerp(c, c2, w * .75); n = lerp(n, n2, w); a = lerp(a, a2, w); } }
if (wald > .01) { f.Lage(WaldC, WaldN, WaldA, S, u / 4.5, ua / 4.5, ub / 4.5, fern, c2, n2, a2); float w = f.Mix(saturate(wald * 1.15), dot(c2, .33) * 2.2); c2 = lerp(c2, dot(c2, .33) * float3(1.10, .98, .80), .5) * lerp(1, float3(1.25, .95, .7), Zeit4.b) * .42; c = lerp(c, c2, w); n = lerp(n, n2, w); a = lerp(a, a2, w); }
if (acker > .01) { f.Lage(ErdeC, ErdeN, ErdeA, S, u / 4, ua / 4, ub / 4, fern, c2, n2, a2); float w = f.Mix(saturate(acker), dot(c2, .33) * 2.4); c2 = lerp(c2, dot(c2, .33) * float3(1.14, .98, .78), .68) * .55; c = lerp(c, c2, w); n = lerp(n, n2, w); a = lerp(a, a2, w); }
if (ufer > .01) { f.Lage(SandC, SandN, SandA, S, u / 3.6, ua / 3.6, ub / 3.6, fern, c2, n2, a2); float w = f.Mix(saturate(ufer * 1.1), .55); float3 c3, a3; float2 n3; float kies = smoothstep(.50, .62, f.F(u * .05 + 90)) * .9; f.Lage(KiesC, KiesN, KiesA, S, u / 3, ua / 3, ub / 3, fern, c3, n3, a3); c2 = lerp(lerp(c2, dot(c2, .33) * float3(1.12, 1.0, .82), .6) * .78, c3 * .72, kies); n2 = lerp(n2, n3, kies); a2 = lerp(a2, a3, kies); c = lerp(c, c2, w); n = lerp(n, n2, w); a = lerp(a, a2, w); }
float3 wn = normalize(n0 + float3(n * 1.15, 0));
// Fels von drei Seiten
float fw = saturate(max(fels, smoothstep(.80, .66, n0.z)) * 1.1);
if (fw > .01) { float3 g = pow(abs(n0), 5); g /= g.x + g.y + g.z; float q = 6.5; float3 cx, cy, cz, ax, ay, az; float2 nx, ny, nz; float3 dxm = Px * .01 / q, dym = Py * .01 / q, mq = m / q;
  f.Lage(FelsC, FelsN, FelsA, S, float2(mq.y, -mq.z), float2(dxm.y, -dxm.z), float2(dym.y, -dym.z), fern * .7, cx, nx, ax); f.Lage(FelsC, FelsN, FelsA, S, float2(mq.x, -mq.z), float2(dxm.x, -dxm.z), float2(dym.x, -dym.z), fern * .7, cy, ny, ay); f.Lage(FelsC, FelsN, FelsA, S, mq.xy, dxm.xy, dym.xy, fern * .7, cz, nz, az);
  c2 = cx * g.x + cy * g.y + cz * g.z; c2 = lerp(c2, dot(c2, .33) * float3(1.03, 1.0, .95), .62) * .74 * lerp(.72, 1.15, f.F(float2(m.x + m.y, m.z * 3) * .06)); float moos = smoothstep(.62, .86, n0.z + (mittel - .45) * .6) * smoothstep(60, 20, m.z); c2 = lerp(c2, c2 * float3(.62, .74, .32) * 1.2, moos * .8); a2 = ax * g.x + ay * g.y + az * g.z; float3 nn = float3(0, nx.x, -nx.y) * g.x + float3(ny.x, 0, -ny.y) * g.y + float3(nz, 0) * g.z;
  float w = f.Mix(fw, dot(c2, .33) * 2.2); c = lerp(c, c2, w); a = lerp(a, a2, w); wn = normalize(lerp(wn, normalize(n0 + nn * 1.35), w)); }
// Nachbarschaft des Meeres: dunkler, glaenzender Saum, darunter Meeresgrund
float nass = smoothstep(1.0 + mittel * .8, .05, m.z); nass = max(nass, Naesse * (.55 + .45 * mittel)); c = lerp(c, c * float3(.52, .50, .48), nass * .85); float rau = lerp(saturate(a.g * 1.05 + .08), .32, nass * .75);
float pfuetze = smoothstep(.55, .9, Naesse) * smoothstep(.60, .68, mittel + acker * .12) * smoothstep(.97, .995, n0.z) * step(1, m.z); rau = lerp(rau, .04, pfuetze); wn = normalize(lerp(wn, n0, pfuetze)); c = lerp(c, c * .45, pfuetze); c = lerp(c, c * float3(.55, .72, .70), smoothstep(0, -6, m.z));
// Asche und Brandspuren
c = lerp(c, float3(.018, .016, .015), saturate(k.b * 1.3) * (.65 + .35 * fein));
// Schnee legt sich auf flache Stellen, auf den Gipfeln bleibt er immer
float gipfel = smoothstep(44, 58, m.z + (gross - .5) * 16); float sw = saturate((max(Schnee, gipfel) * 1.5 - (1 - l * 1.5) * .35 - .12) * 2) * smoothstep(.55, .80, wn.z + (mittel - .5) * .2) * (1 - .55 * acker * (1 - gipfel)) * step(.4, m.z);
if (sw > .01) { f.Lage(FirnC, FirnN, FirnA, S, u / 4, ua / 4, ub / 4, fern, c2, n2, a2); c = lerp(c, lerp(.74, .90, c2), sw); rau = lerp(rau, .62, sw); wn = normalize(lerp(wn, normalize(n0 + float3(n2 * .7, 0)), sw)); a.r = lerp(a.r, 1, sw); }
// Grenze des goettlichen Einflusses und Ring unter der Hand
float d = (k.g - .5) * 80, linie = exp(-pow(d / .55, 2)) * step(.01, k.g) * step(k.g, .99); Glanz = float3(1.0, .72, .28) * linie * Grenze * (.7 + .3 * sin(T * 1.3 + (u.x + u.y) * .15)) * 2.2; if (Hand.a > .1) { float e = abs(length(u - Hand.xy) - Hand.a); Glanz += float3(1.0, .78, .40) * exp(-pow(e / (.10 + weit * .0016), 2)) * 2.4 * Hand.b; } Glanz *= Leucht;
Normale = wn; Rau = rau; AO = lerp(1, a.r, .85); return c;
'''.replace('Lage0: ', ''), 3, {'Normale': 3, 'Rau': 1, 'AO': 1, 'Glanz': 3}, **ein)
    s.an(MP.MP_BASE_COLOR, c, 'return'); s.an(MP.MP_NORMAL, c, 'Normale'); s.an(MP.MP_ROUGHNESS, c, 'Rau'); s.an(MP.MP_AMBIENT_OCCLUSION, c, 'AO'); s.an(MP.MP_EMISSIVE_COLOR, c, 'Glanz'); k = s.n('Constant', r=.35); s.an(MP.MP_SPECULAR, k); s.nutzen('NANITE'); s.fertig()


WELLEN = '''
struct Fn {
  float H(float2 p) { p = frac(p * float2(.1031, .1030)); p += dot(p, p.yx + 33.33); return frac((p.x + p.y) * p.x * 7.13); }
  float R(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); return lerp(lerp(H(i), H(i + float2(1, 0)), f.x), lerp(H(i + float2(0, 1)), H(i + 1), f.x), f.y); }
  // Grosse Duenung: echte Trochoidenwellen, die im Flachen auslaufen
  float3 Duenung(float2 p, float t, float kraft, float2 wind, float tief, inout float2 st) {
    float3 d = 0; float L = 58; float w0 = atan2(wind.y, wind.x); for (int i = 0; i < 9; i++) { float a = w0 + sin(i * 2.4) * (.35 + i * .07); float2 r = float2(cos(a), sin(a)); float k = 6.2832 / L, A = L * .0105 * kraft * saturate(tief / (L * .22) + .03), ph = k * dot(r, p) - sqrt(9.81 * k) * t + i * 1.7; float s, c; sincos(ph, s, c); d += float3(-r * s * A * .85, c * A); st += r * (-s) * A * k; L *= .70; } return d; }
  // Brandung: Kaemme laufen parallel zum Ufer heran
  float Brandung(float2 p, float t, float tief, float kraft) { float z = R(p * .035) * 5 + R(p * .11) * 1.5; float ph = tief * 2.1 + t * .85 + z; float s = pow(saturate(.5 + .5 * sin(ph)), 5); return s * smoothstep(3.4, 1.0, tief) * smoothstep(-.35, .35, tief) * (.16 + .30 * kraft); }
};
Fn f;
'''


def meer():
    s = Stoff('M_Meer', shading_model=unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER, blend_mode=unreal.BlendMode.BLEND_OPAQUE, tangent_space_normal=False, two_sided=False, max_world_position_offset_displacement=900.0); p = s.ort(); w = s.welt('Wind'); t = s.n('Time'); karte = '/Game/Welt/T_Tiefe'; karte = karte if LIB.does_asset_exist(karte) else '/Engine/EngineResources/Black'; tt = s.tex('Tiefe', karte, 'linear')
    v = s.code(WELLEN + '''float2 p = P.xy * .01, uv = (p + 600) / 1200; float2 k = all(uv > 0) && all(uv < 1) ? Tiefe.SampleLevel(TiefeSampler, uv, 0).rg : float2(-30, 1); float tief = max(-k.r, 0), offen = k.g; float2 st = 0; float kraft = lerp(.12, .35 + Wind.z * .95, offen);
float3 d = f.Duenung(p, T, kraft, Wind.xy, tief, st); d.z += f.Brandung(p, T, -k.r, Wind.z) * offen; float weit = length(P.xy) * .00001; return d * 100 * saturate(1.3 - weit * .18);''', 3, P=p, T=t, Wind=w, Tiefe=tt); s.an(MP.MP_WORLD_POSITION_OFFSET, v)
    dx, dy = s.ab(p); cam = s.n('CameraPositionWS'); ct = s.n('TruncateLWC'); ME.connect_material_expressions(cam, '', ct, '')
    c = s.code(WELLEN + '''float2 p = P.xy * .01, uv = (p + 600) / 1200; float2 k = all(uv > 0) && all(uv < 1) ? Tiefe.SampleLevel(TiefeSampler, uv, 0).rg : float2(-30, 1); float tief = max(-k.r, 0), offen = k.g, kraft = lerp(.12, .35 + Wind.z * .95, offen); float2 st = 0; float3 d = f.Duenung(p, T, kraft, Wind.xy, tief, st);
float fuss = max(length(Px.xy), length(Py.xy)) * .01; float w0 = atan2(Wind.y, Wind.x), L = 5.2, rest = 0; float2 q = p, g = 0;
// viele kleine Wellen, die sich gegenseitig verziehen; zu feine gehen in Rauheit ueber
for (int i = 0; i < 20; i++) { float a = w0 + (f.H(float2(i, 3.7)) - .5) * 3.6; float2 r = float2(cos(a), sin(a)); float kk = 6.2832 / L, ph = kk * dot(r, q) - sqrt(9.81 * kk) * T * 1.0 + i * 3.1; float e = exp(sin(ph) - 1), c = cos(ph); float A = .050 * lerp(.45, 1, saturate(kraft)); float sicht = saturate(1.6 - fuss * 3.2 / L); g += r * e * c * A * sicht; rest += (1 - sicht) * A * A * .30; q += r * e * c * L * .030; L *= .80; }
float2 alle = st + g * (.55 + .6 * Wind.z);
float bra = f.Brandung(p, T, -k.r, Wind.z) * offen; float e1 = .12; float2 gb = float2(f.Brandung(p + float2(e1, 0), T, -Tiefe.SampleLevel(TiefeSampler, uv + float2(e1, 0) / 1200, 0).r, Wind.z), f.Brandung(p + float2(0, e1), T, -Tiefe.SampleLevel(TiefeSampler, uv + float2(0, e1) / 1200, 0).r, Wind.z)); alle += (gb * offen - bra) / e1 * .8;
// Schaum: am Saum, auf brechenden Kaemmen und bei Sturm
float2 z = p + d.xy * 1.2; float zell = 1; for (int o = 0; o < 2; o++) { float2 b = z * (o ? 3.1 : 1.15) + T * float2(.05, .03); float2 ib = floor(b), fb = frac(b); float mn = 1, m2 = 1; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { float2 c0 = float2(x, y); float2 h = float2(f.H(ib + c0), f.H(ib + c0 + 17.3)); h = .5 + .42 * sin(T * .6 + 6.28 * h); float dd = length(c0 + h - fb); if (dd < mn) { m2 = mn; mn = dd; } else m2 = min(m2, dd); } zell = min(zell, smoothstep(.02, .26, m2 - mn)); }
float netz = 1 - zell, wolke = f.R(p * .55 + T * .08) * .6 + f.R(p * 1.9) * .4; float schwall = .5 + .5 * sin(T * .55 + f.R(p * .03) * 9), breite = .05 + .22 * schwall * offen; float saum = (1 - smoothstep(0, breite, tief + (wolke - .5) * .16)) * (.05 + .60 * offen), kamm = smoothstep(.07, .26, bra) * offen * smoothstep(.40, .68, f.R(p * .045 + T * .01) * .65 + wolke * .35), sturm = smoothstep(.16, .34, length(st)) * smoothstep(.55, 1.1, Wind.z) * offen * smoothstep(.48, .75, wolke);
float sch = saturate(saum * (.30 + .9 * netz) + kamm * (.16 + .9 * netz) + sturm * (.3 + netz)); sch *= saturate(1.25 - fuss * .35); Schaum = saturate(sch) * .92; Rau = lerp(sqrt(.0022 + rest), .65, Schaum); Normale = normalize(float3(-alle * (1 - Schaum * .5), 1)); return float3(.80, .84, .86);''', 3, {'Normale': 3, 'Rau': 1, 'Schaum': 1}, P=p, Px=dx, Py=dy, T=t, Wind=w, Tiefe=tt, Blick=ct)
    s.an(MP.MP_BASE_COLOR, c, 'return'); s.an(MP.MP_NORMAL, c, 'Normale'); s.an(MP.MP_ROUGHNESS, c, 'Rau'); s.an(MP.MP_OPACITY, c, 'Schaum'); s.an(MP.MP_SPECULAR, s.n('Constant', r=.255)); o = s.n('SingleLayerWaterMaterialOutput')
    for e, aus in ((s.farbe('Streuung', .00004, .00017, .00023), 'ScatteringCoefficients'), (s.farbe('Schlucken', .0052, .00105, .00062), 'AbsorptionCoefficients'), (s.zahl('Phase', .2), 'PhaseG')):
        if not any(ME.connect_material_expressions(e, '', o, x) for x in (aus, ' '.join(['Scattering', 'Coefficients']) if aus[0] == 'S' else 'Absorption Coefficients' if aus[0] == 'A' else 'Phase G')): bericht.append('M_Meer: %s offen, Eingänge: %s' % (aus, list(ME.get_material_expression_input_names(o))))
    s.fertig()


WIND = '''float h = saturate(L.z / max(Hoehe, 1)); float3 w = P * .01; float boe = .5 + .5 * sin(T * .55 - dot(w.xy, Wind.xy) * .045 + sin(w.x * .03 + w.y * .02) * 2); boe = .35 + .65 * boe * boe; float zug = pow(h, 1.6) * Biegen * Wind.z * (boe + .18 * sin(T * 1.9 + w.x * .11 + w.y * .13));
float3 v = float3(Wind.xy * zug, -zug * zug / max(Hoehe, 1) * .5); float q = Flattern * (.25 + Wind.z * boe); v += float3(sin(T * 5.3 + w.x * 9 + w.z * 7), sin(T * 6.1 + w.y * 9 + w.z * 5), sin(T * 7.3 + (w.x + w.y) * 8)) * q; return v;'''


def wind(s, biegen, flattern, hoehe):
    lp = s.n('LocalPosition'); wl = s.code(WIND, 3, L=lp, P=s.ort(), T=s.n('Time'), Wind=s.welt('Wind'), Hoehe=s.zahl('Hoehe', hoehe), Biegen=s.zahl('Biegen', biegen), Flattern=s.zahl('Flattern', flattern)); s.an(MP.MP_WORLD_POSITION_OFFSET, wl); return lp


def pflanze():
    """Blaetter, Nadeln, Gras: lichtdurchlaessig, im Wind, mit Jahreszeiten."""
    s = Stoff('M_Pflanze', shading_model=unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE, blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, opacity_mask_clip_value=.33, max_world_position_offset_displacement=120.0); lp = wind(s, 20, .6, 800); uv = s.n('TextureCoordinate')
    f, n, a, m = s.n('TextureSampleParameter2D', parameter_name='Farbe', texture=LIB.load_asset(WEISS)), s.n('TextureSampleParameter2D', parameter_name='Normale', texture=unreal.load_object(None, NORMAL + '.DefaultNormal'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL), s.n('TextureSampleParameter2D', parameter_name='ARM', texture=LIB.load_asset(WEISS), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR), s.n('TextureSampleParameter2D', parameter_name='Durchsicht', texture=LIB.load_asset(WEISS))
    for e in (f, n, a, m): ME.connect_material_expressions(uv, '', e, 'UVs')
    j = s.welt('Jahreszeit')
    c = s.code(RAUSCH + '''};
Fn f; float3 c = Farbe; float l = dot(c, float3(.3, .6, .1)); float stelle = f.R(P.xy * .0007 + 3) * .6 + Zufall * .4; c *= lerp(.72, 1.20, stelle) * lerp(float3(1.10, 1.0, .78), float3(.92, 1.02, 1.0), Zufall) * Ton.rgb;
float3 herbst = lerp(float3(1.05, .50, .07), float3(.62, .16, .05), smoothstep(.45, .8, stelle)); herbst = lerp(herbst, float3(.95, .72, .12), smoothstep(.4, .15, stelle)); c = lerp(c, herbst * l * 2.6, saturate(Zeit4.b * 1.25) * Laub * .92); c = lerp(c, l * float3(1.3, 1.1, .62), (Zeit4.b * .4 + Zeit4.a * .65) * Gras); c = lerp(c, c * float3(1.06, 1.14, .74), Zeit4.r * .8);
// Im Winter verlieren Laubbaeume ihre Blaetter
float z = f.H(floor(L.xy * .07) + floor(L.z * .07) * 7.3); Maske = Deck * step(z * .98 + .01, 1 - Zeit4.a * Laub * .95); float s = saturate(Schnee * 1.7 - .25) * smoothstep(.15, .75, N.z + (f.R(P.xy * .06) - .5) * .5) * .9; Rau = lerp(saturate(ARM.g + .05) * lerp(1, .55, Naesse), .7, s); Durch = lerp(c * float3(1.2, 1.25, .55) * Leuchten, 0, s); return lerp(c * lerp(1, .78, Naesse), .82, s);''', 3, {'Maske': 1, 'Rau': 1, 'Durch': 3}, Farbe=(f, 'RGB'), Deck=(m, 'R'), ARM=(a, 'RGB'), P=s.ort(), L=lp, N=s.n('VertexNormalWS'), Zufall=s.n('PerInstanceRandom'), Zeit4=j, Schnee=s.welt('Schnee'), Naesse=s.welt('Naesse'), Laub=s.zahl('Laub', 0), Gras=s.zahl('Gras', 0), Leuchten=s.zahl('Leuchten', .55), Ton=s.farbe('Ton', 1, 1, 1))
    s.an(MP.MP_BASE_COLOR, c, 'return'); s.an(MP.MP_ROUGHNESS, c, 'Rau'); s.an(MP.MP_OPACITY_MASK, c, 'Maske'); s.an(MP.MP_SUBSURFACE_COLOR, c, 'Durch'); s.an(MP.MP_NORMAL, n, 'RGB'); s.an(MP.MP_AMBIENT_OCCLUSION, a, 'R'); s.an(MP.MP_SPECULAR, s.n('Constant', r=.3)); s.nutzen('NANITE', 'INSTANCED_STATIC_MESHES'); s.fertig()


def fest(name='M_Fest', bewegt=False):
    """Fels, Rinde und Gegenstaende mit eigener Textur; Moos und Schnee legen sich darauf."""
    s = Stoff(name, max_world_position_offset_displacement=120.0 if bewegt else 0.0); uv = s.n('TextureCoordinate')
    if bewegt: wind(s, 20, 0, 800)
    f, n, a = s.n('TextureSampleParameter2D', parameter_name='Farbe', texture=LIB.load_asset(WEISS)), s.n('TextureSampleParameter2D', parameter_name='Normale', texture=unreal.load_object(None, NORMAL + '.DefaultNormal'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL), s.n('TextureSampleParameter2D', parameter_name='ARM', texture=LIB.load_asset(WEISS), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    for e in (f, n, a): ME.connect_material_expressions(uv, '', e, 'UVs')
    nw = s.n('Transform', transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_TANGENT, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD); ME.connect_material_expressions(n, 'RGB', nw, '')
    c = s.code(RAUSCH + '''};
Fn f; float3 m = P * .01; float r = f.F(m.xy * .6 + m.z * .3); float3 c = Farbe * Ton.rgb * lerp(.88, 1.12, Zufall); float moos = Moos * smoothstep(.45, .85, N.z + (r - .45) * 1.1); c = lerp(c, dot(c, .33) * float3(.52, .70, .20) * 1.5, moos * .85);
float nass = max(Naesse * .9, smoothstep(1.3, .1, m.z + r * .7) * Ufer); c *= lerp(1, .50, nass); Rau = lerp(saturate(ARM.g + .04), .22, nass * .8); float s = saturate(max(Schnee, Gipfel * smoothstep(46, 58, m.z)) * 1.6 - .2) * smoothstep(.40, .72, N.z + (r - .45) * .5) * step(.5, m.z); Rau = lerp(Rau, .65, s); AO = lerp(ARM.r, 1, s); return lerp(c, .84, s);''', 3, {'Rau': 1, 'AO': 1}, Farbe=(f, 'RGB'), ARM=(a, 'RGB'), P=s.ort(), N=nw, Zufall=s.n('PerInstanceRandom'), Schnee=s.welt('Schnee'), Naesse=s.welt('Naesse'), Moos=s.zahl('Moos', .6), Ufer=s.zahl('Ufer', 1), Gipfel=s.zahl('Gipfel', 1), Ton=s.farbe('Ton', 1, 1, 1))
    s.an(MP.MP_BASE_COLOR, c, 'return'); s.an(MP.MP_ROUGHNESS, c, 'Rau'); s.an(MP.MP_AMBIENT_OCCLUSION, c, 'AO'); s.an(MP.MP_NORMAL, n, 'RGB'); s.an(MP.MP_SPECULAR, s.n('Constant', r=.4)); s.nutzen('NANITE', 'INSTANCED_STATIC_MESHES'); s.fertig()


BAUSTOFFE = {  # Textur, Kachel in Metern, Ton, Streuung, Metall, Rauheit mal, Glut, Tuch, gedreht
    'putz': ('white_plaster_02', 2.6, (1.10, 1.05, .95), .10, 0, 1, 0, 0, 0), 'ocker': ('rough_plaster_broken', 3.2, (1.0, .95, .88), .10, 0, 1, 0, 0, 0), 'bruchstein': ('rustic_stone_wall_02', 2.2, (1, .98, .94), .22, 0, 1, 0, 0, 0), 'quader': ('seaworn_sandstone_brick', 2.4, (1.05, 1.0, .92), .25, 0, 1, 0, 0, 0),
    'marmor': ('plastered_wall', 2.2, (1.45, 1.42, 1.34), .10, 0, .62, 0, 0, 0), 'terrakotta': ('red_plaster_weathered', 1.4, (1.05, .74, .58), .60, 0, 1, 0, 0, 0), 'holz': ('weathered_brown_planks', 1.5, (1.0, .92, .82), .50, 0, 1, 0, 0, 1), 'rinde': ('bark_brown_02', .9, (1, .95, .9), .30, 0, 1, 0, 0, 0),
    'stroh': ('reed_roof_04', 1.9, (1.0, .92, .74), .35, 0, 1, 0, 0, 0), 'stoff': ('rough_linen', .55, (0, 0, 0), .25, 0, 1, 0, 1, 0), 'fahne': ('rough_linen', .55, (0, 0, 0), .12, 0, 1, 0, 1, 0), 'erde': ('brown_mud_leaves_01', 3, (.95, .85, .75), .05, 0, 1, 0, 0, 0), 'pflaster': ('stone_pathway', 2.3, (1, 1, 1), .10, 0, 1, 0, 0, 0), 'fels': ('rock_face_03', 3.2, (1, 1, 1), .25, 0, 1, 0, 0, 0), 'leder': ('brown_leather', .8, (1, .95, .9), .3, 0, 1, 0, 0, 0),
    'bronze': ('', 1, (.36, .22, .10), .35, 1, .36, 0, 0, 0), 'gold': ('', 1, (.95, .66, .26), .10, 1, .24, 0, 0, 0), 'dunkel': ('', 1, (.018, .014, .011), .2, 0, .9, 0, 0, 0), 'laub': ('', 1, (.075, .16, .030), .9, 0, .7, 0, 2, 0), 'korn': ('', 1, (.58, .40, .14), .5, 0, .8, 0, 3, 0), 'glut': ('', 1, (.9, .22, .04), .6, 0, .9, 1, 0, 0), 'wasser': ('', 1, (.012, .035, .035), 0, 0, .05, 0, 0, 0)}


def bau():
    s = Stoff('M_Bau', two_sided=False, max_world_position_offset_displacement=40.0); vc = s.n('VertexColor'); uv0 = s.n('TextureCoordinate'); kachel, gedreht = s.zahl('Kachel', 2), s.zahl('Gedreht', 0); uv = s.code('float2 u = UV / max(K, .01); return G > .5 ? float2(u.y, u.x) : u;', 2, UV=uv0, K=kachel, G=gedreht)
    f, n, a = s.n('TextureSampleParameter2D', parameter_name='Farbe', texture=LIB.load_asset(WEISS)), s.n('TextureSampleParameter2D', parameter_name='Normale', texture=unreal.load_object(None, NORMAL + '.DefaultNormal'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL), s.n('TextureSampleParameter2D', parameter_name='ARM', texture=LIB.load_asset(WEISS), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    for e in (f, n, a): ME.connect_material_expressions(uv, '', e, 'UVs')
    lp = s.n('LocalPosition'); p = s.ort(); nv = s.n('VertexNormalWS'); brand, team, grund = s.zahl('Brand', 0, 0), s.zahl('Team', 0, 1), s.zahl('Grund', 0, 2)
    c = s.code(RAUSCH + '''};
Fn f; float3 m = P * .01; float r = f.F(m.xy * .8 + m.z * .7), gross = f.F(m.xy * .17 + m.z * .11); float3 c = Farbe * Ton.rgb; if (Tuch > .5 && Tuch < 1.5) { float g = dot(Farbe, .33) * 2.6; c = g * lerp(float3(.62, .55, .43), Ton2.rgb, Fahne); float3 t = Team > .5 ? float3(.42, .035, .018) : float3(.030, .085, .30); c = lerp(c, g * t, Fahne * (1 - Ton2.a)); }
c *= lerp(1 - Streu, 1 + Streu * .55, V.r) * lerp(.82, 1.10, gross);
// Schmutz steigt vom Boden auf, Regen zieht Streifen, Moos waechst im Schatten
float hoch = m.z - Grund; float dreck = smoothstep(1.3, 0, hoch + r * .9) * (1 - Glut) * (1 - .6 * Metall); c = lerp(c, c * float3(.52, .44, .34), dreck * .75); float lauf = smoothstep(.55, .8, f.R(float2((m.x + m.y) * 2.2, m.z * .16))) * (1 - abs(N.z)); c *= 1 - lauf * .22; float moos = smoothstep(.56, .72, r + .22 * N.z) * (1 - Metall) * (1 - step(.5, Tuch)) * .5; c = lerp(c, dot(c, .33) * float3(.55, .68, .25) * 1.3, moos);
float russ = saturate(Brand * 1.5 - r * .7); c = lerp(c, float3(.015, .013, .012), russ); Rau = lerp(saturate(ARM.g * RauMal), .30, Naesse * .65 * (1 - Metall)); c *= lerp(1, .62, Naesse * (1 - Metall)); float s = saturate(Schnee * 1.7 - .25) * smoothstep(.35, .70, N.z + (r - .45) * .4) * (1 - Glut); Rau = lerp(Rau, .68, s); Met = Metall * (1 - s) * (1 - russ); AO = ARM.r;
// Glut: feine Adern im verkohlten Holz, nur solange es brennt. Fenster und Tueren leuchten abends warm von innen.
float ader = pow(saturate(1 - abs(f.F(m.xy * 2.6 + m.z * float2(2.1, 1.7)) * 2 - .94)), 20) * smoothstep(.35, .7, f.R(m.xy * 1.1 + m.z * .9 + 3)) * (.7 + .3 * sin(T * 5 + m.x * 3 + m.z * 4)) * smoothstep(.45, .85, Brand);
float kohle = Glut > .5 ? lerp(.25, 1.25, f.R(m.xy * 9 + m.z * 7 + T * .25)) : 0;
Licht = (Glut * kohle * float3(1.0, .24, .035) * (4 + 1.5 * sin(T * 9 + m.x * 5) * sin(T * 13 + m.y * 4)) * lerp(.7, 1.3, V.r) + ader * float3(1, .17, .015) * 5 + Fenster * An * float3(1, .36, .075) * (1 - abs(N.z)) * lerp(.5, 1.3, V.r) * lerp(.55, 1.25, f.R(m.xy * 2.3 + m.z * 3.1)) * (.92 + .08 * sin(T * 3 + m.x + m.y)) * 2.2) * Leucht; return lerp(c, .84, s);''', 3, {'Rau': 1, 'AO': 1, 'Met': 1, 'Licht': 3}, Fenster=s.zahl('Fenster', 0), An=s.zahl('An', 0, 5), Farbe=(f, 'RGB'), ARM=(a, 'RGB'), V=vc, P=p, N=nv, T=s.n('Time'), Leucht=s.welt('Leucht'), Schnee=s.welt('Schnee'), Naesse=s.welt('Naesse'), Streu=s.zahl('Streu', .2), Metall=s.zahl('Metall', 0), RauMal=s.zahl('RauMal', 1), Glut=s.zahl('Glut', 0), Tuch=s.zahl('Tuch', 0), Fahne=s.zahl('Fahne', 0), Ton=s.farbe('Ton', 1, 1, 1), Ton2=(s.farbe('Ton2', 0, 0, 0, 0), 'RGBA'), Brand=brand, Team=team, Grund=grund)
    w = s.code('''if (Tuch < .5) return 0; float3 m = P * .01; float boe = .6 + .4 * sin(T * .8 + m.x * .06 + m.y * .05); float k = Tuch < 1.5 ? 5.5 : Tuch < 2.5 ? 1.6 : 9 * saturate(L.z * .01); float a = T * (Tuch < 1.5 ? 3.1 : 2.3); return float3(Wind.xy * (sin(a + m.z * 3 + dot(m.xy, Wind.xy) * 4) * .7 + (Tuch > 2.5 ? .8 : 0)), sin(a * 1.3 + m.x * 2.5 + m.y * 2.1) * .6) * k * (.15 + Wind.z) * boe * (Tuch < 1.5 ? lerp(.35, 1, Fahne) : 1);''', 3, P=p, L=lp, T=s.n('Time'), Wind=s.welt('Wind'), Tuch=s.zahl('Tuch', 0), Fahne=s.zahl('Fahne', 0))
    s.an(MP.MP_BASE_COLOR, c, 'return'); s.an(MP.MP_ROUGHNESS, c, 'Rau'); s.an(MP.MP_AMBIENT_OCCLUSION, c, 'AO'); s.an(MP.MP_METALLIC, c, 'Met'); s.an(MP.MP_EMISSIVE_COLOR, c, 'Licht'); s.an(MP.MP_NORMAL, n, 'RGB'); s.an(MP.MP_WORLD_POSITION_OFFSET, w)
    mk = s.code('float3 m = P * .01; return Bau > .999 ? 1 : step(m.z - Grund + sin(m.x * 2.1) * .12 + sin(m.y * 2.7) * .12, Bau * HoeheG);', 1, P=p, Bau=s.zahl('Bau', 1, 3), Grund=grund, HoeheG=s.zahl('HoeheG', 10, 4)); s.an(MP.MP_OPACITY_MASK, mk); s.nutzen('NANITE', 'INSTANCED_STATIC_MESHES', 'SKELETAL_MESH'); s.fertig()
    for k, (t, ka, ton, st, me, ra, gl, tu, ge) in BAUSTOFFE.items():
        for zusatz in ('', '_bau'):
            i = instanz('MI_' + k + zusatz, 'M_Bau')
            if t: textur(i, 'Farbe', B + t + '_farbe'); textur(i, 'Normale', B + t + '_normal'); textur(i, 'ARM', B + t + '_arm')
            for q, w_ in dict(Kachel=ka, Streu=st, Metall=me, RauMal=ra, Glut=gl, Tuch=tu, Gedreht=ge, Fahne=1 if k == 'fahne' else 0, Fenster=1 if k == 'dunkel' else 0).items(): ME.set_material_instance_scalar_parameter_value(i, q, w_)
            ME.set_material_instance_vector_parameter_value(i, 'Ton', unreal.LinearColor(*ton, 1)); o = i.get_editor_property('base_property_overrides')
            if zusatz: o.set_editor_property('override_blend_mode', True); o.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
            # Strohlagen sind einfache Flaechen, deren Vorderseite nach unten zeigt
            if k in ('laub', 'korn', 'stroh'): o.set_editor_property('override_two_sided', True); o.set_editor_property('two_sided', True)
            i.set_editor_property('base_property_overrides', o); ME.update_material_instance(i); LIB.save_loaded_asset(i)


def instanz(name, mutter, ordner=PFAD):
    pfad = ordner + '/' + name; i = LIB.load_asset(pfad) if LIB.does_asset_exist(pfad) else TOOLS.create_asset(name, ordner, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    ME.set_material_instance_parent(i, LIB.load_asset(PFAD + '/' + mutter)); return i


def textur(i, name, pfad):
    t = LIB.load_asset(pfad)
    if not t: bericht.append('Textur fehlt: ' + pfad); return
    ME.set_material_instance_texture_parameter_value(i, name, t)


def rauch():
    """Teilchen: Feuer, Rauch, Explosion, Funken. Alles berechnet, keine Bilder noetig. Eigene Daten je Teilchen: Alter, Farbe, Deckung."""
    kopf = RAUSCH + '''};
Fn f; float2 q = UV * 2 - 1; float s = Zufall * 57 + R * 3; float alter = saturate(Alter); '''
    formen = {
        # Flammenzunge: unten breit, oben spitz, das Muster steigt auf und franst aus
        'M_Feuer': '''float2 p = float2(UV.x * 2.1, UV.y * 1.5 + alter * 2.1) + s; float n = f.F(p * 1.5), n2 = f.F(p * 3.7 + 9); float breit = lerp(.42, 1.0, smoothstep(0, .8, UV.y)); float2 k = float2(q.x / breit + (n - .47) * .7, q.y * .92 - .06); float d = saturate((1 - length(k)) * 1.7 + (n - .47) * 1.5 + (n2 - .47) * .8 - alter * .55); d = smoothstep(.04, .95, d) * smoothstep(1, .82, abs(q.x)) * smoothstep(1, .82, abs(q.y)); Deck = A * d;
return (float3(1, .17, .018) * d + float3(1, .42, .07) * d * d * 2.2 + float3(1, .80, .42) * pow(d, 5) * 3.2) * float3(R, G, B) * A * 1.5 * Leucht;''',
        # Rauch: Schwaden mit weichem Rand, die mit dem Alter zerreissen
        'M_Rauch': '''float2 p = UV * 2.3 + s + float2(0, alter * .5); float n = f.F(p + f.F(p * 1.3) * .8), n2 = f.F(p * 3.1 + 4); float d = saturate(1 - length(q)); float w = d * 1.5 + (n - .47) * 1.3 + (n2 - .47) * .45 - .12 - alter * .30; Deck = smoothstep(0, .62, w) * smoothstep(0, .25, d) * A; return float3(R, G, B) * lerp(.72, 1.18, n);''',
        # Feuerball: erst gluehend, dann dunkler Qualm
        'M_Explosion': '''float2 p = UV * 2.0 + s + float2(0, alter * .7); float n = f.F(p + f.F(p * 1.6 + 3) * 1.1), n2 = f.F(p * 3.6); float d = saturate(1 - length(q)); float w = d * 1.9 + (n - .47) * 1.5 + (n2 - .47) * .6 - .15 - alter * .55; Deck = smoothstep(0, .45, w) * smoothstep(0, .2, d) * A; float h = saturate(1.25 - alter * 2.1 + (n2 - .47) * 1.6 + d * .5); return (float3(1, .20, .025) * h * 2 + float3(1, .62, .22) * h * h * h * 5) * float3(R, G, B) * Leucht + float3(.028, .024, .021) * Leucht * .30;''',
        'M_Funke': '''float d = saturate(1 - length(q)); Deck = d; return float3(R, G, B) * (pow(d, 2.2) * 2 + pow(d, 9) * 8) * A * Leucht;'''}
    for name, misch in (('M_Feuer', unreal.BlendMode.BLEND_ADDITIVE), ('M_Rauch', unreal.BlendMode.BLEND_TRANSLUCENT), ('M_Explosion', unreal.BlendMode.BLEND_TRANSLUCENT), ('M_Funke', unreal.BlendMode.BLEND_ADDITIVE)):
        licht = name == 'M_Rauch'; s = Stoff(name, blend_mode=misch, shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT if licht else unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
        if licht: s.m.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
        d = [s.n('PerInstanceCustomData', data_index=i, const_default_value=w) for i, w in enumerate((.3, 1, 1, 1, 1))]
        c = s.code(kopf + formen[name], 3, {'Deck': 1}, Leucht=s.welt('Leucht'), Alter=d[0], R=d[1], G=d[2], B=d[3], A=d[4], UV=s.n('TextureCoordinate'), Zufall=s.n('PerInstanceRandom'))
        s.an(MP.MP_BASE_COLOR if licht else MP.MP_EMISSIVE_COLOR, c, 'return'); s.an(MP.MP_OPACITY, c, 'Deck'); s.nutzen('INSTANCED_STATIC_MESHES'); s.fertig()


def schirm():
    """Schutzkuppel: am Rand hell, in der Mitte fast unsichtbar, mit wandernden Waben."""
    s = Stoff('M_Schirm', blend_mode=unreal.BlendMode.BLEND_ADDITIVE, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    c = s.code(RAUSCH + '''};
Fn f; float3 m = P * .01; float rand = pow(1 - saturate(abs(dot(normalize(N), normalize(V)))), 3); float2 q = float2(atan2(N.y, N.x) * 9, N.z * 12); float w = f.R(q + T * float2(.15, .4)) * f.R(q * 2.3 - T * .3); float kante = exp(-pow((m.z - .2) * .8, 2)); return float3(.30, .62, 1.0) * (rand * 1.3 + w * .35 + .03 + kante * .2) * Leucht;''', 3, P=s.ort(), N=s.n('VertexNormalWS'), V=s.n('CameraVectorWS'), T=s.n('Time'), Leucht=s.welt('Leucht'))
    s.an(MP.MP_EMISSIVE_COLOR, c); s.fertig()


def natur():
    """Gibt allen Naturmodellen unsere eigenen Materialien mit Wind, Moos, Schnee und Jahreszeiten."""
    for name in sorted({p.split('/')[3] for p in LIB.list_assets('/Game/Natur') if p.split('/')[3] != 'Boeden'}):
        alle = [LIB.load_asset(p) for p in LIB.list_assets('/Game/Natur/' + name)]; tex = {a.get_name().lower(): a for a in alle if isinstance(a, unreal.Texture2D)}
        for netz in (a for a in alle if isinstance(a, unreal.StaticMesh)):
            g = netz.get_bounding_box(); hoehe = max(20, g.max.z); gras = name.startswith(('grass', 'dandelion', 'celandine')); busch = name.startswith(('shrub', 'fern')); baum = 'tree_0' in name or 'sapling' in name or name.startswith('island_tree') or name == 'tree_small_02'
            baum = baum and 'dead' not in name; stoffe = []
            if time.time() - START > 400: bericht.append('OFFEN ab ' + name); return
            for nr, sm in enumerate(netz.get_editor_property('static_materials')):
                slot = str(sm.get_editor_property('material_slot_name')).lower(); mi = 'MI_%s' % slot; blatt = gras or busch or any(x in slot for x in ('leaves', 'twig')); kern = slot.replace('_branches_dead', '_branches').replace('_dead_branches', '_bark').replace('_trunk_c', '_bark')
                def finde(*arten):
                    for basis in (kern, kern.replace('tree_small_02_branches', 'tree_small_02_branch'), kern.replace('tree_small_02_trunk', 'tree_small_02'), name):
                        for art in arten:
                            for k, t in tex.items():
                                if k.startswith(basis + '_' + art): return t
                i = instanz(mi, 'M_Pflanze' if blatt else 'M_FestWind' if baum else 'M_Fest', '/Game/Natur/Stoffe')
                for p, t in (('Farbe', finde('diff')), ('Normale', finde('nor')), ('ARM', finde('arm', 'rough'))):
                    if t: ME.set_material_instance_texture_parameter_value(i, p, t)
                    else: bericht.append('%s: %s fehlt (%s)' % (name, p, slot))
                if blatt:
                    d = next((a for a in alle if isinstance(a, unreal.Texture2D) and a.get_name().startswith('durchsicht')), None)
                    if d: ME.set_material_instance_texture_parameter_value(i, 'Durchsicht', d)
                    else: bericht.append(name + ': Durchsicht fehlt')
                    nadel = any(x in name for x in ('fir', 'pine')); werte = dict(Hoehe=hoehe, Laub=1 if baum and not nadel else .5 if busch else 0, Gras=1 if gras else .5 if busch else 0, Flattern=.5 if baum else .25, Biegen=34 if baum else 9 if busch else 7, Leuchten=.35 if nadel else .6)
                else: werte = dict(Hoehe=hoehe, Biegen=34, Moos=.5 if baum else .6) if baum else dict(Moos=.25 if 'coast' in name or 'sand' in name else .0 if name.startswith(('wooden', 'wicker', 'kite')) else .6, Gipfel=0 if name.startswith(('wooden', 'wicker', 'kite')) else 1)
                for q, w in werte.items(): ME.set_material_instance_scalar_parameter_value(i, q, w)
                ME.update_material_instance(i); LIB.save_loaded_asset(i); stoffe.append(i)
            if hasattr(unreal.Werkzeug, 'setze_stoffe') and not os.environ.get('NUR_STOFFE'): unreal.Werkzeug.setze_stoffe(netz, stoffe, 2 if baum else 1 if busch or gras else 0)
        bericht.append('Natur %s ok' % name)


if __name__ == '__main__':
    sammlung()
    for name, f in (('boden', boden), ('meer', meer), ('pflanze', pflanze), ('fest', fest), ('festwind', lambda: fest('M_FestWind', True)), ('bau', bau), ('rauch', rauch), ('schirm', schirm), ('natur', natur)):
        if NUR and name not in NUR: continue
        try: f()
        except Exception as e:
            import traceback
            bericht.append('FEHLER %s: %s' % (name, traceback.format_exc()))
    with open(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'stoffe.txt'), 'w', encoding='utf-8') as d: d.write('\n'.join(bericht) + '\n')
