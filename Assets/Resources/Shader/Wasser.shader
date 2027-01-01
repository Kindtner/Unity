// Meer und Seen: Wellen, Tiefe aus der Höhenkarte, Schaum am Ufer, Himmelsspiegelung, Eis im Winter.
Shader "Goetterhand/Wasser"
{
    Properties { _Hoehe ("Höhenkarte", 2D) = "black" {} }
    SubShader
    {
        Tags { "RenderPipeline"="UniversalPipeline" "RenderType"="Transparent" "Queue"="Transparent-50" }
        Pass
        {
            Name "ForwardLit" Tags { "LightMode"="UniversalForward" }
            Blend SrcAlpha OneMinusSrcAlpha ZWrite On
            HLSLPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile _ _MAIN_LIGHT_SHADOWS _MAIN_LIGHT_SHADOWS_CASCADE
            #include "Assets/Resources/Shader/Gemeinsam.hlsl"
            CBUFFER_START(UnityPerMaterial)
                float4 _Hoehe_ST;
            CBUFFER_END
            TEXTURE2D(_Hoehe); SAMPLER(sampler_Hoehe); float4 _GHSeen[8];
            struct Ein { float4 pos : POSITION; }; struct Aus { float4 cs : SV_POSITION; float3 ws : TEXCOORD0; };
            float Grund(float2 p) { float2 u = (p + 600.0) / 1200.0; float aussen = max(max(-u.x, u.x - 1.0), max(-u.y, u.y - 1.0)); return aussen > 0.0 ? -16.0 : SAMPLE_TEXTURE2D_LOD(_Hoehe, sampler_Hoehe, u, 0).r; }
            float SeeMaske(float2 p) { float s = 0; [unroll] for (int i = 0; i < 8; i++) if (_GHSeen[i].z > 0.0) s = max(s, 1.0 - smoothstep(_GHSeen[i].z * 1.25, _GHSeen[i].z * 1.7, distance(p, _GHSeen[i].xy))); return s; }
            Aus vert(Ein e)
            {
                Aus a; float3 p = TransformObjectToWorld(e.pos.xyz); float t = _Time.y, k = (0.35 + 1.3 * _GHWetter.w) * (1.0 - 0.9 * SeeMaske(p.xz)) * saturate(-Grund(p.xz) * 0.25);
                p.y += (sin(p.x * 0.11 + t * 1.1) * 0.34 + sin(p.z * 0.16 - t * 1.35 + p.x * 0.05) * 0.24) * k; a.ws = p; a.cs = TransformWorldToHClip(p); return a;
            }
            float3 Welle(float2 p, float t, float s)
            {
                float2 e = float2(0.35, 0); float2 q = p * 0.16; float2 v1 = float2(t * 0.16, t * 0.10), v2 = float2(-t * 0.13, t * 0.17);
                #define WH(u) (Rauschen((u) + v1) + Rauschen((u) * 2.3 + v2) * 0.5 + Rauschen((u) * 6.1 - v1 * 2.0) * 0.22)
                float h = WH(q), hx = WH(q + e.xy), hz = WH(q + e.yx); return normalize(float3((h - hx) * s, 1, (h - hz) * s));
            }
            half4 frag(Aus a) : SV_Target
            {
                float3 p = a.ws; float t = _Time.y; float tiefe = max(0.0, -Grund(p.xz)); float ent = distance(p, _WorldSpaceCameraPos); float see = SeeMaske(p.xz);
                float3 n = Welle(p.xz, t, (0.30 + 0.5 * _GHWetter.w) * (1.0 - 0.6 * see) / (1.0 + ent * 0.006));
                if (_GHWetter.z > 0.02) { float2 g = p.xz * 1.6, z = floor(g); float r = Hash21(z), q = frac(t * 1.5 + r); float d = length(frac(g) - 0.5); n.xz += normalize(frac(g) - 0.5 + 1e-4) * sin((d - q * 0.5) * 40.0) * exp(-abs(d - q * 0.5) * 18.0) * (1.0 - q) * 0.35 * _GHWetter.z * saturate(1.0 - ent / 90.0); n = normalize(n); }
                float3 v = GetWorldSpaceNormalizeViewDir(p); float fr = 0.02 + 0.98 * pow(1.0 - saturate(dot(n, v)), 5.0); float3 r = reflect(-v, n); r.y = abs(r.y);
                Light l = GetMainLight(TransformWorldToShadowCoord(p)); half3 licht = l.color * (0.35 + 0.65 * l.shadowAttenuation) * saturate(l.direction.y * 1.4 + 0.15) + Umgebung(float3(0, 1, 0));
                half3 flach = lerp(half3(0.10, 0.46, 0.44), half3(0.12, 0.34, 0.32), see), tief = lerp(half3(0.008, 0.085, 0.16), half3(0.015, 0.10, 0.12), see);
                half3 c = lerp(flach, tief, 1.0 - exp(-tiefe * 0.34)) * licht * 0.85; c = lerp(c, HimmelsFarbe(r), fr);
                c += l.color * l.shadowAttenuation * pow(saturate(dot(r, l.direction)), 380.0) * 5.0;
                float rand = Rauschen(p.xz * 0.9 + t * 0.25) * 0.6 + Rauschen(p.xz * 2.7 - t * 0.4) * 0.4; float lauf = sin(tiefe * 5.5 - t * 1.25 + Rauschen(p.xz * 0.12) * 6.0) * 0.5 + 0.5;
                float schaum = saturate((1.0 - saturate(tiefe * 1.5)) * 1.5 - rand * 0.8) + saturate(1.0 - tiefe * 0.55) * step(0.62, lauf * rand + 0.12) * 0.6 * (1.0 - see);
                schaum += saturate(_GHWetter.w - 0.45) * step(0.80, Rauschen(p.xz * 0.35 + t * 0.3) * 0.7 + rand * 0.45) * (1.0 - see); c = lerp(c, licht * 0.72, saturate(schaum) * 0.85);
                float alpha = saturate(0.30 + tiefe * 0.75 + fr + schaum * 0.5);
                float eis = see * saturate(_GHWetter.x * 2.2 - 0.9 - Rauschen(p.xz * 0.2) * 0.25); if (eis > 0.01) { float riss = 1.0 - smoothstep(0.0, 0.035, abs(Rauschen(p.xz * 0.35) - 0.5)); half3 ec = lerp(half3(0.55, 0.72, 0.80), half3(0.88, 0.94, 0.98), Fbm(p.xz * 0.25) + riss * 0.3) * licht * 0.75; c = lerp(c, lerp(ec, HimmelsFarbe(reflect(-v, float3(0, 1, 0))), 0.18), eis); alpha = lerp(alpha, 0.97, eis); }
                return half4(Dunst(c, p), alpha);
            }
            ENDHLSL
        }
    }
}
