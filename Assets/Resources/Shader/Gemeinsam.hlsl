#ifndef GOETTERHAND_GEMEINSAM
#define GOETTERHAND_GEMEINSAM
// Spiegelungen kommen aus der Umgebungsfarbe, so braucht es keine gebackene Reflexionssonde.
#define _ENVIRONMENTREFLECTIONS_OFF 1
#include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"
#include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Lighting.hlsl"

// Globale Werte, die das Spiel jeden Frame setzt (Shader.SetGlobal...)
float4 _GHWetter;      // x Schnee, y Nässe, z Regen, w Wind
float4 _GHJahr;        // x Herbst, y Frühling, z Winter (kahl), w Nacht
float4 _GHNebel;       // rgb Farbe, a Dichte
float4 _GHSonneDir;    // xyz Richtung zur Sonne, w Höhe
float4 _GHSonneFarbe;
float4 _GHHimmelOben, _GHHimmelUnten;
float4 _GHUmOben, _GHUmUnten; // Umgebungslicht von oben und unten
float  _GHWolken;
float3 Umgebung(float3 n) { return lerp(_GHUmUnten.rgb, _GHUmOben.rgb, n.y * 0.5 + 0.5); }

float Hash21(float2 p) { p = frac(p * float2(123.34, 456.21)); p += dot(p, p + 45.32); return frac(p.x * p.y); }
float Rauschen(float2 p)
{
    float2 i = floor(p), f = frac(p); f = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(Hash21(i), Hash21(i + float2(1, 0)), f.x), lerp(Hash21(i + float2(0, 1)), Hash21(i + float2(1, 1)), f.x), f.y);
}
float Fbm(float2 p) { float s = 0, a = 0.5; [unroll] for (int i = 0; i < 4; i++) { s += a * Rauschen(p); p = p * 2.03 + 17.1; a *= 0.5; } return s; }

float3 HimmelsFarbe(float3 d)
{
    float y = saturate(d.y);
    float3 c = lerp(_GHHimmelUnten.rgb, _GHHimmelOben.rgb, 1.0 - exp(-y * 4.2));
    float s = saturate(dot(d, _GHSonneDir.xyz));
    return c + _GHSonneFarbe.rgb * (pow(s, 8.0) * 0.10 + pow(s, 90.0) * 0.35) * (1.0 - _GHWolken * 0.8);
}
float3 Dunst(float3 farbe, float3 posWS)
{
    float3 v = posWS - _WorldSpaceCameraPos; float d = length(v); float tief = exp(-max(posWS.y, 0.0) * 0.022);
    float f = 1.0 - exp(-pow(d * _GHNebel.a, 1.35) * (0.45 + 0.55 * tief));
    float s = saturate(dot(v / max(d, 0.001), _GHSonneDir.xyz));
    return lerp(farbe, _GHNebel.rgb + _GHSonneFarbe.rgb * pow(s, 8.0) * 0.18, saturate(f));
}
float3 Windversatz(float3 posWS, float staerke)
{
    float t = _Time.y * (1.0 + _GHWetter.w * 0.8);
    float w = sin(t * 1.3 + posWS.x * 0.08 + posWS.z * 0.06) * 0.6 + sin(t * 2.7 + posWS.x * 0.31 - posWS.z * 0.22) * 0.3;
    float z = sin(t * 7.1 + posWS.x * 1.7 + posWS.y * 2.3 + posWS.z * 1.3) * 0.16;
    return float3(w + z, z * 0.5, w * 0.55 - z) * staerke * (0.35 + _GHWetter.w);
}
half4 Beleuchte(float3 posWS, float4 posCS, float3 n, half3 albedo, half metall, half glatt, half3 glut, half ao, half alpha)
{
    InputData i = (InputData)0;
    i.positionWS = posWS; i.positionCS = posCS; i.normalWS = n; i.viewDirectionWS = GetWorldSpaceNormalizeViewDir(posWS);
#if defined(_MAIN_LIGHT_SHADOWS_SCREEN)
    i.shadowCoord = ComputeScreenPos(TransformWorldToHClip(posWS));
#else
    i.shadowCoord = TransformWorldToShadowCoord(posWS);
#endif
    i.bakedGI = Umgebung(n); i.normalizedScreenSpaceUV = GetNormalizedScreenSpaceUV(posCS); i.shadowMask = half4(1, 1, 1, 1);
    SurfaceData s = (SurfaceData)0;
    s.albedo = albedo; s.metallic = metall; s.smoothness = glatt; s.emission = glut; s.occlusion = ao; s.alpha = alpha; s.normalTS = half3(0, 0, 1);
    half4 c = UniversalFragmentPBR(i, s);
    c.rgb = Dunst(c.rgb, posWS); return c;
}
float3 _LightDirection;
float4 SchattenPosition(float3 posWS, float3 n)
{
    float4 p = TransformWorldToHClip(ApplyShadowBias(posWS, n, _LightDirection));
#if UNITY_REVERSED_Z
    p.z = min(p.z, UNITY_NEAR_CLIP_VALUE);
#else
    p.z = max(p.z, UNITY_NEAR_CLIP_VALUE);
#endif
    return p;
}
#endif
