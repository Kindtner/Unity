// Partikel: weiche Punkte, Tropfen und Ringe ohne Textur. _Art: 0 Punkt, 1 Rauch, 2 Tropfen, 3 Strahl.
Shader "Goetterhand/Funke"
{
    Properties { _Art ("Art", Float) = 0 _Staerke ("Stärke", Float) = 1 [HideInInspector] _Dst ("Dst", Float) = 1 }
    SubShader
    {
        Tags { "RenderPipeline"="UniversalPipeline" "Queue"="Transparent" "RenderType"="Transparent" }
        Cull Off ZWrite Off Blend SrcAlpha [_Dst]
        Pass
        {
            Tags { "LightMode"="UniversalForward" }
            HLSLPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            #include "Assets/Resources/Shader/Gemeinsam.hlsl"
            CBUFFER_START(UnityPerMaterial)
                float _Art, _Staerke, _Dst;
            CBUFFER_END
            struct Ein { float4 pos : POSITION; half4 c : COLOR; float2 uv : TEXCOORD0; }; struct Aus { float4 cs : SV_POSITION; half4 c : COLOR; float2 uv : TEXCOORD0; float3 ws : TEXCOORD1; };
            Aus vert(Ein e) { Aus a; a.ws = TransformObjectToWorld(e.pos.xyz); a.cs = TransformWorldToHClip(a.ws); a.c = e.c; a.uv = e.uv * 2.0 - 1.0; return a; }
            half4 frag(Aus a) : SV_Target
            {
                float r = length(a.uv), al;
                if (_Art < 0.5) al = pow(saturate(1.0 - r), 2.2) * 1.3;
                else if (_Art < 1.5) al = saturate(1.0 - r) * saturate(0.35 + Fbm(a.uv * 1.8 + a.ws.xz * 0.15 + a.c.r * 9.0));
                else if (_Art < 2.5) al = saturate(1.0 - abs(a.uv.x)) * saturate(1.0 - abs(a.uv.y)) * 0.6;
                else al = pow(saturate(1.0 - abs(a.uv.y)), 3.0);
                half3 c = a.c.rgb * _Staerke; if (_Art > 0.5 && _Art < 1.5) c *= Umgebung(float3(0, 1, 0)) + _GHSonneFarbe.rgb * 0.35;
                return half4(c, saturate(al * a.c.a));
            }
            ENDHLSL
        }
    }
}
