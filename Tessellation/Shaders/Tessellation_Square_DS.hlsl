#include "Tessellation.hlsli"

[domain("tri")]
float4 DS(SquarePatchTess patchTess,
    float3 weights : SV_DomainLocation,
    const OutputPatch<HullOut, 3> tri) : SV_Position
{
    float3 pos = tri[0].posL * weights[0] +
        tri[1].posL * weights[1] +
        tri[2].posL * weights[2];
    
    pos = normalize(pos) * g_SquareRadius;
    float4 posH = mul(float4(pos, 1.0f), g_WorldViewProj);
    
    return posH;

}