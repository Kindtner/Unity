// Grashalme: gebackene Büschel je Feld, wiegen im Wind und schrumpfen mit der Entfernung.
Shader "Goetterhand/Gras"
{
    Properties { _Maske ("Maske", 2D) = "black" {} _Weite ("Sichtweite", Float) = 95 }
    SubShader
    {
        Tags { "RenderPipeline"="UniversalPipeline" "RenderType"="Opaque" "Queue"="Geometry+10" }
        Cull Off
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
            #include "Assets/Resources/Shader/Gemeinsam.hlsl"
            CBUFFER_START(UnityPerMaterial)
                float4 _Maske_ST; float _Weite;
            CBUFFER_END
            TEXTURE2D(_Maske); SAMPLER(sampler_Maske);
            struct Ein { float4 pos : POSITION; float3 n : NORMAL; float4 uv : TEXCOORD0; }; // uv: x Zufall, y 0 unten..1 oben, zw Fußpunkt
            struct Aus { float4 cs : SV_POSITION; float3 ws : TEXCOORD0; float3 n : TEXCOORD1; float3 uv : TEXCOORD2; };
            Aus vert(Ein e)
            {
                Aus a; float3 p = TransformObjectToWorld(e.pos.xyz); float3 fuss = float3(e.uv.z, p.y, e.uv.w);
                float4 m = SAMPLE_TEXTURE2D_LOD(_Maske, sampler_Maske, (fuss.xz + 600.0) / 1200.0, 0);
                float weg = saturate(1.0 - max(max(m.r, m.g), m.b) * 2.2) * saturate((1.0 - distance(fuss, _WorldSpaceCameraPos) / _Weite) * 3.5 + e.uv.x * 0.6 - 0.3) * (1.0 - 0.72 * _GHWetter.x) * (1.0 - 0.25 * _GHJahr.z);
                float unten = e.pos.y - e.n.y; // n.y trägt die Höhe über dem Boden
                p = lerp(float3(fuss.x, unten, fuss.z), p, weg); p += Windversatz(p, 0.42 * e.uv.y * e.uv.y * weg);
                a.ws = p; a.cs = TransformWorldToHClip(p); a.n = normalize(float3(e.n.x, 1.3, e.n.z)); a.uv = float3(e.uv.xy, weg); return a;
            }
            half4 frag(Aus a) : SV_Target
            {
                clip(a.uv.z - 0.04); float gross = Fbm(a.ws.xz * 0.021);
                half3 jung = lerp(half3(0.10, 0.215, 0.032), half3(0.20, 0.31, 0.062), gross * 1.2), alt = lerp(half3(0.42, 0.33, 0.12), half3(0.33, 0.24, 0.08), gross);
                half3 c = lerp(jung, alt, saturate(_GHJahr.x * 0.65 + _GHJahr.z * 0.75 + (a.uv.x - 0.72) * 0.6)) * lerp(0.42, 1.25, a.uv.y) * (0.85 + 0.3 * a.uv.x);
                c = lerp(c, half3(0.85, 0.9, 0.97), saturate(_GHWetter.x * 1.3 - 0.15) * saturate(a.uv.y * 1.6)); c *= 1.0 - 0.2 * _GHWetter.y;
                Light l = GetMainLight(TransformWorldToShadowCoord(a.ws)); float3 v = GetWorldSpaceNormalizeViewDir(a.ws);
                half3 durch = c * l.color * l.shadowAttenuation * pow(saturate(dot(-v, l.direction)), 4.0) * a.uv.y * 0.9;
                return Beleuchte(a.ws, a.cs, normalize(a.n), c, 0, 0.12 + 0.3 * _GHWetter.y, durch, lerp(0.5, 1.0, a.uv.y), 1);
            }
            ENDHLSL
        }
    }
}
