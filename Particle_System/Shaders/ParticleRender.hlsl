#include "ParticleData.hlsl"

StructuredBuffer<Particle> g_RenderBuffer : register(t0);
Texture2D g_ParticleTexture : register(t1);
SamplerState g_Sam : register(s0);

struct VS_Input
{
    uint vertexID : SV_VertexID;
};

struct GS_Input
{
    float3 posL : Position;
    float  time : Time;
};

struct PS_Input
{
    float4 posH : SV_Position;
    float4 color : COLOR;
    float2 texcoord : TEXCOORD;
};

GS_Input Particle_VS(VS_Input vIn)
{
    GS_Input vOut;
    
    // 現在のパーティクルリストから指定IDのパーティクルを取り出す
    vOut.posL = g_RenderBuffer[vIn.vertexID].pos;
    vOut.time = g_RenderBuffer[vIn.vertexID].time;
    return vOut;
}

[maxvertexcount(4)]
void Particle_GS(point GS_Input input[1], inout TriangleStream<PS_Input> spriteStream)
{
    PS_Input gOut;
    
    // 重力源からパーティクルまでの距離を正規化する
    float dist = saturate(length(input[0].posL - g_ConsumerPos.xyz) / 100.0f);
    // 正規化された係数に基づいて色を補間する
    float opacity = 1.0f - smoothstep(0.0f, 1.0f, input[0].time / 1.0f);
    float4 color = float4(0.2f, 0.2f, 1.0f, 1.0f) * dist + float4(0.1f, 0.1f, 0.1f, 1.0f) * (1.0f - dist);
    
    // WorldSpace -> ViewSpace
    float4 posV = mul(float4(input[0].posL, 1.0f), g_WorldView);
    
    // 2つの三角形を生成する
    for (int i = 0; i < 4; ++i)
    {
        gOut.posH = mul(posV + s_positions[i], g_Proj);
        gOut.color = float4(color.xyz, 1.0f);
        gOut.texcoord = s_texcoords[i];
        
        spriteStream.Append(gOut);
    }

    // 頂点を四辺形に展開する
    spriteStream.RestartStrip();

}

float4 Particle_PS(PS_Input pIn) : SV_Target
{
    float4 color = g_ParticleTexture.Sample(g_Sam, pIn.texcoord);
    color = color * pIn.color;
  
    return color;
}