// Himmel mit Sonne, Mond, Sternen und ziehenden Wolken.
Shader "Goetterhand/Himmel"
{
    SubShader
    {
        Tags { "RenderPipeline"="UniversalPipeline" "Queue"="Background" "RenderType"="Background" "PreviewType"="Skybox" }
        Cull Off ZWrite Off
        Pass
        {
            HLSLPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            #include "Assets/Resources/Shader/Gemeinsam.hlsl"
            float4 _GHMondDir; float _GHBlitz;
            struct Ein { float4 pos : POSITION; }; struct Aus { float4 cs : SV_POSITION; float3 d : TEXCOORD0; };
            Aus vert(Ein e) { Aus a; a.cs = TransformObjectToHClip(e.pos.xyz); a.d = e.pos.xyz; return a; }
            half4 frag(Aus a) : SV_Target
            {
                float3 d = normalize(a.d); float3 c = HimmelsFarbe(d); float nacht = _GHJahr.w;
                float s = dot(d, _GHSonneDir.xyz); c += _GHSonneFarbe.rgb * smoothstep(0.99955, 0.99985, s) * 14.0 * (1.0 - _GHWolken * 0.95);
                if (d.y > 0.0 && nacht > 0.02)
                {
                    float2 u = d.xz / (1.0 + d.y) * 190.0; float2 z = floor(u); float h = Hash21(z); float2 q = frac(u) - 0.5 - (float2(Hash21(z + 7.0), Hash21(z + 13.0)) - 0.5) * 0.7;
                    c += step(0.955, h) * smoothstep(0.16, 0.02, length(q)) * (0.5 + 0.5 * sin(_Time.y * 2.5 + h * 300.0)) * nacht * saturate(d.y * 5.0) * 1.6 * (1.0 - _GHWolken);
                    float m = dot(d, _GHMondDir.xyz); c += half3(0.85, 0.9, 1.0) * (smoothstep(0.9990, 0.9993, m) * (1.0 - 0.35 * Rauschen(d.xy * 90.0)) * 2.2 + pow(saturate(m), 220.0) * 0.25) * nacht * (1.0 - _GHWolken * 0.9);
                }
                if (d.y > 0.015)
                {
                    float2 w = d.xz / (d.y + 0.11) * 0.95 + _Time.y * float2(0.006, 0.0035) * (1.0 + 2.0 * _GHWetter.w); float f = Fbm(w) * 0.72 + Fbm(w * 2.9 + 9.0) * 0.34; float g = lerp(0.64, 0.24, _GHWolken); float di = smoothstep(g, g + 0.24, f);
                    float li = saturate((f - (Fbm((w + _GHSonneDir.xz * 0.14)) * 0.72 + Fbm((w + _GHSonneDir.xz * 0.14) * 2.9 + 9.0) * 0.34)) * 3.2 + 0.55);
                    float3 hell = _GHSonneFarbe.rgb * 0.62 + _GHHimmelOben.rgb * 0.55 + 0.05, dunkel = lerp(_GHHimmelUnten.rgb, _GHHimmelOben.rgb, 0.4) * (0.82 - 0.40 * _GHWolken); float3 wc = lerp(dunkel, hell, li * (1.0 - 0.7 * _GHWolken)) + _GHBlitz * float3(0.8, 0.85, 1.0);
                    c = lerp(c, wc, di * saturate(d.y * 7.0 - 0.1) * 0.93);
                }
                c = lerp(c, _GHNebel.rgb, saturate(1.0 - d.y * lerp(9.0, 1.6, saturate(_GHNebel.a * 130.0 - 0.35)))); return half4(c, 1);
            }
            ENDHLSL
        }
    }
}
