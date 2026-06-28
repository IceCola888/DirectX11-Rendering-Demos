#include "Tessellation.hlsli"

[domain("quad")]
VertexPosHNormalWColor DS(QuadPatchTess patchTess,
    float2 uv : SV_DomainLocation,
    const OutputPatch<VertexPosNormalColorOut, 16> bezPatch)
{
    VertexPosHNormalWColor dsOut;
    
    float4 basisU = BernsteinBasis(uv.x);
    float4 basisV = BernsteinBasis(uv.y);
    
    float4 dBasisU = dBernsteinBasis(uv.x);
    float4 dBasisV = dBernsteinBasis(uv.y);
    
    float3 dPdu = CubicBezierSum(bezPatch, dBasisU, basisV);
    float3 dPdv = CubicBezierSum(bezPatch, basisU, dBasisV);
    
    float3 normal = normalize(mul(cross(dPdu, dPdv), (float3x3) g_WorldInvTranspose));
    
    // 贝塞尔曲面插值
    float3 p = CubicBezierSum(bezPatch, basisU, basisV);
    
    dsOut.posH = mul(float4(p, 1.0f), g_WorldViewProj);
    dsOut.normalW = normal;
    dsOut.color = float4(1.0f, 1.0f, 1.0f, 1.0f);
    
    return dsOut;
}
