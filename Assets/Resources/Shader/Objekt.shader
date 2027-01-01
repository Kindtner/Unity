// Ein Shader für Gebäude, Figuren, Bäume und Pflanzen: PBR mit Wind, Laubfarben, Schnee und Nässe.
Shader "Goetterhand/Objekt"
{
    Properties
    {
        _BaseMap ("Farbe", 2D) = "white" {}
        _BaseColor ("Ton", Color) = (1,1,1,1)
        _Cutoff ("Ausschnitt", Range(0,1)) = 0
        _Wind ("Wind", Range(0,1)) = 0
        _Laub ("Laub (1 Laubbaum, 2 Nadelbaum, 3 Pflanze)", Float) = 0
        _Glatt ("Glätte", Range(0,1)) = 0.15
        _Metall ("Metall", Range(0,1)) = 0
        _Schneehalt ("Schnee bleibt liegen", Range(0,1)) = 1
        [HDR] _Glut ("Leuchten", Color) = (0,0,0,0)
        _Bau ("Baufortschritt", Range(0,1)) = 1
        _BauHoehe ("Höhe", Float) = 8
        [Enum(UnityEngine.Rendering.CullMode)] _Cull ("Cull", Float) = 2
        [HideInInspector] _Src ("Src", Float) = 1
        [HideInInspector] _Dst ("Dst", Float) = 0
        [HideInInspector] _ZW ("ZWrite", Float) = 1
    }
    SubShader
    {
        Tags { "RenderPipeline"="UniversalPipeline" "RenderType"="Opaque" "Queue"="Geometry" }
        Cull [_Cull]
        HLSLINCLUDE
        #include "Assets/Resources/Shader/Gemeinsam.hlsl"
        CBUFFER_START(UnityPerMaterial)
            float4 _BaseMap_ST; half4 _BaseColor; half4 _Glut;
            half _Cutoff, _Wind, _Laub, _Glatt, _Metall, _Schneehalt, _Bau; float _BauHoehe, _Cull, _Src, _Dst, _ZW;
        CBUFFER_END
        TEXTURE2D(_BaseMap); SAMPLER(sampler_BaseMap);
        struct Ein { float4 pos : POSITION; float3 n : NORMAL; float2 uv : TEXCOORD0; UNITY_VERTEX_INPUT_INSTANCE_ID };
        struct Aus { float4 cs : SV_POSITION; float2 uv : TEXCOORD0; float3 ws : TEXCOORD1; float3 n : TEXCOORD2; float2 zufall : TEXCOORD3; UNITY_VERTEX_INPUT_INSTANCE_ID };
        Aus Aufbereiten(Ein e, bool schatten)
        {
            Aus a = (Aus)0; UNITY_SETUP_INSTANCE_ID(e); UNITY_TRANSFER_INSTANCE_ID(e, a);
            float3 ws = TransformObjectToWorld(e.pos.xyz); float3 mitte = TransformObjectToWorld(float3(0, 0, 0));
            float h = max(ws.y - mitte.y, 0.0);
            ws += Windversatz(ws, _Wind * saturate(h * 0.16) * (0.3 + 0.1 * h));
            a.ws = ws; a.n = TransformObjectToWorldNormal(e.n); a.uv = e.uv * _BaseMap_ST.xy + _BaseMap_ST.zw;
            a.zufall = float2(Hash21(floor(mitte.xz * 3.7)), h); a.cs = schatten ? SchattenPosition(ws, a.n) : TransformWorldToHClip(ws); return a;
        }
        half Ausschnitt(Aus a)
        {
            half al = SAMPLE_TEXTURE2D(_BaseMap, sampler_BaseMap, a.uv).a;
            if (_Laub > 0.5 && _Laub < 1.5) { float weg = _GHJahr.z * 1.15; clip(Hash21(floor(a.uv * 5.0) + a.zufall.x * 31.0) - weg * 0.86); }
            if (_Cutoff > 0.001) clip(al - _Cutoff);
            clip(_Bau * 1.05 * _BauHoehe + 0.05 - a.zufall.y + (_Bau < 0.999 ? (Rauschen(a.ws.xz * 1.3) - 0.5) * 0.9 : 1000.0));
            return al;
        }
        ENDHLSL

        Pass
        {
            Name "ForwardLit" Tags { "LightMode"="UniversalForward" }
            Blend [_Src] [_Dst] ZWrite [_ZW]
            HLSLPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile_instancing
            #pragma multi_compile _ _MAIN_LIGHT_SHADOWS _MAIN_LIGHT_SHADOWS_CASCADE _MAIN_LIGHT_SHADOWS_SCREEN
            #pragma multi_compile _ _ADDITIONAL_LIGHTS
            #pragma multi_compile_fragment _ _ADDITIONAL_LIGHT_SHADOWS
            #pragma multi_compile_fragment _ _SHADOWS_SOFT
            #pragma multi_compile_fragment _ _SCREEN_SPACE_OCCLUSION
            Aus vert(Ein e) { return Aufbereiten(e, false); }
            half4 frag(Aus a, bool vorne : SV_IsFrontFace) : SV_Target
            {
                UNITY_SETUP_INSTANCE_ID(a);
                half al = Ausschnitt(a);
                half3 c = SAMPLE_TEXTURE2D(_BaseMap, sampler_BaseMap, a.uv).rgb * _BaseColor.rgb;
                float3 n = normalize(a.n) * (vorne || _Laub > 0.5 ? 1.0 : -1.0); half ao = 1;
                float z = a.zufall.x;
                if (_Laub > 0.5)
                {
                    half hell = dot(c, half3(0.3, 0.6, 0.1));
                    c *= lerp(half3(0.82, 0.92, 0.75), half3(1.12, 1.06, 0.95), z);
                    if (_Laub < 1.5)
                    {
                        half3 herbst = lerp(half3(1.0, 0.56, 0.08), half3(0.86, 0.17, 0.05), frac(z * 7.3)) * (hell * 2.0 + 0.10);
                        c = lerp(c, herbst, saturate(_GHJahr.x * 1.5 - frac(z * 3.1) * 0.5));
                        half3 bluete = lerp(half3(1.0, 0.55, 0.70), half3(1.0, 0.86, 0.90), frac(z * 5.7)) * (hell * 1.6 + 0.35);
                        c = lerp(c, bluete, _GHJahr.y * step(0.68, z) * step(0.35, Hash21(floor(a.uv * 6.0) + 3.0)) * 0.9);
                    }
                    else if (_Laub > 2.5) c = lerp(c, half3(0.52, 0.42, 0.18) * (hell * 2.0 + 0.2), saturate(_GHJahr.x * 0.7 + _GHJahr.z * 0.8));
                    ao = saturate(0.45 + a.zufall.y * 0.12); n = normalize(n + float3(0, 0.55, 0));
                }
                half schnee = saturate((n.y * 0.5 + 0.5 + (Rauschen(a.ws.xz * 2.1) - 0.5) * 0.5 - (1.15 - _GHWetter.x * 0.62)) * 5.0) * _Schneehalt * step(0.02, _GHWetter.x);
                c = lerp(c, half3(0.86, 0.91, 0.97), schnee);
                half nass = _GHWetter.y * (1.0 - schnee); c *= 1.0 - 0.28 * nass;
                half3 glut = _Glut.rgb;
                if (_Laub > 0.5)
                {   // Licht scheint durch die Blätter
                    Light l = GetMainLight(TransformWorldToShadowCoord(a.ws)); float3 v = GetWorldSpaceNormalizeViewDir(a.ws);
                    glut += c * l.color * l.shadowAttenuation * pow(saturate(dot(-v, normalize(l.direction + n * 0.3))), 3.0) * 0.55;
                }
                half4 o = Beleuchte(a.ws, a.cs, n, c, _Metall, saturate(_Glatt + nass * 0.35), glut, ao, _BaseColor.a);
                if (_Src > 1.5) { float r = pow(1.0 - saturate(dot(n, GetWorldSpaceNormalizeViewDir(a.ws))), 2.0); o.rgb += _Glut.rgb * r * 2.0; o.a = saturate(_BaseColor.a * (0.35 + r)); }
                return o;
            }
            ENDHLSL
        }
        Pass
        {
            Name "ShadowCaster" Tags { "LightMode"="ShadowCaster" } ZWrite On ColorMask 0
            HLSLPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile_instancing
            Aus vert(Ein e) { return Aufbereiten(e, true); }
            half4 frag(Aus a) : SV_Target { Ausschnitt(a); return 0; }
            ENDHLSL
        }
        Pass
        {
            Name "DepthOnly" Tags { "LightMode"="DepthOnly" } ZWrite On ColorMask R
            HLSLPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile_instancing
            Aus vert(Ein e) { return Aufbereiten(e, false); }
            half4 frag(Aus a) : SV_Target { Ausschnitt(a); return a.cs.z; }
            ENDHLSL
        }
        Pass
        {
            Name "DepthNormals" Tags { "LightMode"="DepthNormals" } ZWrite On
            HLSLPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile_instancing
            Aus vert(Ein e) { return Aufbereiten(e, false); }
            half4 frag(Aus a) : SV_Target { Ausschnitt(a); return half4(normalize(a.n), 0); }
            ENDHLSL
        }
    }
}
