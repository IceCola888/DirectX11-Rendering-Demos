#include "Tessellation.hlsli"

#if defined SURFACE

    float4 PS(VertexPosHNormalWColor pIn ) : SV_Target
    {
        pIn.normalW = normalize(pIn.normalW);
        float4 color = g_Color;
        return float4(pIn.normalW,1.0f);

    }

#else
float4 PS(float4 posH : SV_Position) : SV_Target
{
    return g_Color;
}

#endif
