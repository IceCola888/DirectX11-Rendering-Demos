#include "Tessellation.hlsli"

SquarePatchTess SquareConstantHS(InputPatch<VertexOut, 3> patch, uint patchId : SV_PrimitiveID)
{
    SquarePatchTess pt;
    
    pt.edgeTess[0] = g_SquareTessFactor;
    pt.edgeTess[1] = g_SquareTessFactor;
    pt.edgeTess[2] = g_SquareTessFactor;
    pt.InsideTess = g_SquareTessFactor;
    
    return pt;
}

[domain("tri")]
[partitioning("integer")]
[outputtopology("triangle_cw")]
[outputcontrolpoints(3)]
[patchconstantfunc("SquareConstantHS")]
[maxtessfactor(32.0f)]
float3 HS(InputPatch<VertexOut, 3> patch,
            uint i : SV_OutputControlPointID,
            uint patchId : SV_PrimitiveID) : POSITION
{
    return patch[i].posL;
}