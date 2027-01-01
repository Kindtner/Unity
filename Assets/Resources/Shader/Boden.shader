// Gelände: fünf Bodenschichten nach Höhe, Steigung und Maske gemischt, mit Schnee, Nässe und Pfützen.
Shader "Goetterhand/Boden"
{
    Properties
    {
        _Gras ("Gras", 2D) = "gray" {} _Fels ("Fels", 2D) = "gray" {} _Sand ("Sand", 2D) = "gray" {} _Erde ("Erde", 2D) = "gray" {} _SchneeTex ("Schnee", 2D) = "gray" {}
        _Maske ("Maske: R Weg, G Erde, B verbrannt", 2D) = "black" {}
    }
    SubShader
    {
        Tags { "RenderPipeline"="UniversalPipeline" "RenderType"="Opaque" "Queue"="Geometry" }
        HLSLINCLUDE
        #include "Assets/Resources/Shader/Gemeinsam.hlsl"
        CBUFFER_START(UnityPerMaterial)
            float4 _Gras_ST;
        CBUFFER_END
        TEXTURE2D(_Gras); SAMPLER(sampler_Gras); TEXTURE2D(_Fels); TEXTURE2D(_Sand); TEXTURE2D(_Erde); TEXTURE2D(_SchneeTex); TEXTURE2D(_Maske); SAMPLER(sampler_Maske);
        float4 _GHKreis[8]; float4 _GHKreisFarbe[8];
        struct Ein { float4 pos : POSITION; float3 n : NORMAL; };
        struct Aus { float4 cs : SV_POSITION; float3 ws : TEXCOORD0; float3 n : TEXCOORD1; };
        Aus Bereite(Ein e, bool schatten) { Aus a; a.ws = TransformObjectToWorld(e.pos.xyz); a.n = TransformObjectToWorldNormal(e.n); a.cs = schatten ? SchattenPosition(a.ws, a.n) : TransformWorldToHClip(a.ws); return a; }
        ENDHLSL
        Pass
        {
            Name "ForwardLit" Tags { "LightMode"="UniversalForward" }
            HLSLPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile _ _MAIN_LIGHT_SHADOWS _MAIN_LIGHT_SHADOWS_CASCADE _MAIN_LIGHT_SHADOWS_SCREEN
            #pragma multi_compile _ _ADDITIONAL_LIGHTS
            #pragma multi_compile_fragment _ _ADDITIONAL_LIGHT_SHADOWS
            #pragma multi_compile_fragment _ _SHADOWS_SOFT
            #pragma multi_compile_fragment _ _SCREEN_SPACE_OCCLUSION
            #define PROBE(t, uv) SAMPLE_TEXTURE2D(t, sampler_Gras, uv)
            Aus vert(Ein e) { return Bereite(e, false); }
            half4 frag(Aus a) : SV_Target
            {
                float3 p = a.ws, n = normalize(a.n); float gross = Fbm(p.xz * 0.021), mittel = Rauschen(p.xz * 0.13), fein = Rauschen(p.xz * 0.9);
                float ent = distance(p, _WorldSpaceCameraPos); float nah = saturate(1.0 - ent / 130.0);
                float4 maske = SAMPLE_TEXTURE2D(_Maske, sampler_Maske, (p.xz + 600.0) / 1200.0);
                // zwei Größen gegen sichtbare Wiederholung
                half4 g = lerp(PROBE(_Gras, p.xz * 0.045), PROBE(_Gras, p.xz * 0.23), 0.35 + 0.4 * nah);
                half4 s = PROBE(_Sand, p.xz * 0.16), e = PROBE(_Erde, p.xz * 0.14), w = PROBE(_SchneeTex, p.xz * 0.09);
                float3 b = pow(abs(n), 4.0); b /= b.x + b.y + b.z;
                half4 f = PROBE(_Fels, p.zy * 0.075) * b.x + PROBE(_Fels, p.xz * 0.075) * b.y + PROBE(_Fels, p.xy * 0.075) * b.z;

                half3 jung = lerp(half3(0.085, 0.185, 0.028), half3(0.165, 0.265, 0.050), gross * 1.2);
                half3 alt = lerp(half3(0.34, 0.27, 0.095), half3(0.27, 0.20, 0.07), gross);
                half3 gras = lerp(jung, alt, saturate(_GHJahr.x * 0.65 + _GHJahr.z * 0.75 + (mittel - 0.6) * 0.5)) * (0.45 + 1.1 * g.r);
                half3 fels = lerp(half3(0.24, 0.225, 0.205), half3(0.37, 0.35, 0.32), mittel) * (0.30 + 1.4 * f.r);
                fels = lerp(fels, half3(0.13, 0.19, 0.06) * (0.5 + f.r), saturate((n.y - 0.62) * 3.0) * saturate(gross * 2.2 - 0.9) * 0.7);
                half3 sand = lerp(half3(0.56, 0.455, 0.29), half3(0.66, 0.56, 0.385), mittel) * (0.5 + s.r);
                half3 erde = lerp(half3(0.215, 0.145, 0.085), half3(0.30, 0.21, 0.125), mittel) * (0.4 + 1.2 * e.r);

                float steil = 1.0 - n.y; float wSand = saturate((2.3 + gross * 1.8 - p.y) * 1.3 + (s.r - 0.5)); float wFels = saturate((steil - 0.20 + (f.r - 0.5) * 0.14 + (gross - 0.45) * 0.10 + max(p.y - 24.0, 0.0) * 0.006) * 9.0);
                float wErde = saturate(maske.g * 1.5 - 0.15 + (e.r - 0.5) * 0.7); float wWeg = saturate(maske.r * 1.7 - 0.35 + (e.r - 0.5) * 0.8);
                half4 pack = g; half3 c = gras;
                c = lerp(c, erde, wErde); pack = lerp(pack, e, wErde); c = lerp(c, sand, wSand); pack = lerp(pack, s, wSand); c = lerp(c, fels, wFels); pack = lerp(pack, f, wFels);
                half3 weg = lerp(half3(0.36, 0.285, 0.19), half3(0.47, 0.39, 0.28), fein) * (0.5 + e.r); c = lerp(c, weg, wWeg); pack = lerp(pack, e, wWeg);
                c = lerp(c, half3(0.035, 0.03, 0.028), maske.b * 0.85);

                float3 nd = float3((pack.g - 0.5) * 2.0, 0, (pack.b - 0.5) * 2.0) * lerp(0.35, 0.95, nah); float3 nn = normalize(n + nd);
                float berg = saturate((p.y - 33.0 - gross * 14.0) * 0.12); float menge = max(_GHWetter.x * (1.0 - wWeg * 0.35), berg);
                half schnee = saturate((nn.y + (w.r - 0.5) * 0.5 + (mittel - 0.5) * 0.35 - (1.32 - menge * 0.85)) * 5.0) * step(0.02, menge) * saturate(p.y * 1.2);
                c = lerp(c, half3(0.84, 0.89, 0.96) * (0.72 + 0.5 * w.r), schnee); nn = normalize(lerp(nn, n + float3(w.g - 0.5, 0, w.b - 0.5) * 0.7, schnee));
                half nass = max(_GHWetter.y * (1.0 - schnee), saturate(0.75 - p.y * 1.1)); float pf = saturate((Rauschen(p.xz * 0.28) - 0.60 + wWeg * 0.10) * 9.0) * saturate((n.y - 0.965) * 60.0) * saturate(_GHWetter.y * 1.6 - 0.6) * (1.0 - schnee);
                c *= 1.0 - 0.38 * nass; half glatt = lerp(0.08 + 0.18 * (1.0 - pack.a), 0.5, nass * 0.6); glatt = lerp(glatt, 0.30, schnee);
                half3 glut = 0;
                if (pf > 0.01) { float2 r = float2(Rauschen(p.xz * 5.0 + _Time.y * 2.0), Rauschen(p.zx * 5.0 - _Time.y * 2.2)) - 0.5; nn = normalize(lerp(nn, float3(r.x * 0.12 * _GHWetter.z, 1, r.y * 0.12 * _GHWetter.z), pf)); float3 v = -GetWorldSpaceNormalizeViewDir(p); float fr = 0.03 + 0.97 * pow(1.0 - saturate(dot(-v, nn)), 5.0); c *= 1.0 - 0.5 * pf; glut += HimmelsFarbe(reflect(v, nn)) * fr * pf; glatt = lerp(glatt, 0.9, pf); }
                // Einfluss, Wunderradius, Auswahl
                [unroll] for (int i = 0; i < 8; i++)
                {
                    if (_GHKreis[i].w <= 0.0) continue; float d = distance(p.xz, _GHKreis[i].xy) - _GHKreis[i].z; float br = abs(_GHKreis[i].w);
                    float ring = exp(-d * d / (br * br)) * (0.65 + 0.35 * sin(atan2(p.z - _GHKreis[i].y, p.x - _GHKreis[i].x + 1e-5) * 18.0 + _Time.y * 2.0)); float innen = saturate(-d / max(_GHKreis[i].z, 0.01)) * 0.0 + step(d, 0.0) * _GHKreisFarbe[i].a;
                    glut += _GHKreisFarbe[i].rgb * (ring + innen);
                }
                float kluft = saturate(0.55 + pack.r * 0.9);
                return Beleuchte(p, a.cs, nn, c, 0, glatt, glut, kluft, 1);
            }
            ENDHLSL
        }
        Pass
        {
            Name "ShadowCaster" Tags { "LightMode"="ShadowCaster" } ColorMask 0
            HLSLPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            Aus vert(Ein e) { return Bereite(e, true); }
            half4 frag(Aus a) : SV_Target { return 0; }
            ENDHLSL
        }
        Pass
        {
            Name "DepthOnly" Tags { "LightMode"="DepthOnly" } ColorMask R
            HLSLPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            Aus vert(Ein e) { return Bereite(e, false); }
            half4 frag(Aus a) : SV_Target { return a.cs.z; }
            ENDHLSL
        }
        Pass
        {
            Name "DepthNormals" Tags { "LightMode"="DepthNormals" }
            HLSLPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            Aus vert(Ein e) { return Bereite(e, false); }
            half4 frag(Aus a) : SV_Target { return half4(normalize(a.n), 0); }
            ENDHLSL
        }
    }
}
