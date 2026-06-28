#include "PostProcess.hlsl"

// 単一の三角形でNDC空間全体をカバーする
// (-1, 1)________ (3, 1)
//        |   |  /
// (-1,-1)|___|/ (1, -1)   
//        |  /
// (-1,-3)|/      
void Composite_VS(uint vertexID : SV_VertexID,
		out float4 posH : SV_Position,
		out float2 texcoord : TEXCOORD)
{
    float2 grid = float2((vertexID << 1) & 2, vertexID & 2);
    float2 xy = grid * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f);
    texcoord = grid * float2(1.0f, 1.0f);
    posH = float4(xy, 1.0f, 1.0f);
}

float4 Composite_PS(float4 posH : SV_Position, float2 texcoord : TEXCOORD) : SV_TARGET
{
    float4 c = g_Input.SampleLevel(g_SamPointClamp, texcoord, 0.0f);
    float4 e = g_EdgeInput.SampleLevel(g_SamPointClamp, texcoord, 0.0f);
    // 元画像とエッジ画像を乗算する
    return c * e;
    
}