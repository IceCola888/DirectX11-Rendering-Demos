
cbuffer CBUpdateSettings : register(b0)
{
    float  g_WaveConstant0;     // 現在の時点の係数
    float  g_WaveConstant1;     // 前の時点の係数
    float  g_WaveConstant2;     // 現在の時点の位置係数
    float  g_DisturbMagnitude;  // 高さのノイズ
    
    uint2  g_DisturbIndex;      
    float2 g_Pad;
}

RWTexture2D<float> g_PrevSolInput : register(u0);
RWTexture2D<float> g_CurrSolInput : register(u1);
RWTexture2D<float> g_Output : register(u2);


[numthreads(1, 1, 1)]
void WavesDisturb_CS(uint3 DTid : SV_DispatchThreadID)
{
    // 境界チェックは不要：  
    // -- 範囲外の読み込み結果は0であり、期待する境界処理と一致する  
    // -- 範囲外への書き込みは実行されない
    uint x = g_DisturbIndex.x;
    uint y = g_DisturbIndex.y;
    
    float halfMag = 0.5f * g_DisturbMagnitude;
    
    // RW型リソースは読み書き可能なため、+=が使用できる
    g_Output[uint2(x, y)] += g_DisturbMagnitude;
    
    g_Output[uint2(x + 1, y)] += halfMag;
    g_Output[uint2(x - 1, y)] += halfMag;
    g_Output[uint2(x, y + 1)] += halfMag;
    g_Output[uint2(x, y - 1)] += halfMag;
    
    g_Output[uint2(x + 1, y + 1)] += halfMag;
    g_Output[uint2(x + 1, y - 1)] += halfMag;
    g_Output[uint2(x - 1, y + 1)] += halfMag;
    g_Output[uint2(x - 1, y - 1)] += halfMag;
}


[numthreads(16, 16, 1)]
void WavesUpdate_CS(uint3 DTid : SV_DispatchThreadID)
{
    // 境界チェックは不要：  
    // -- 範囲外の読み込み結果は0であり、期待する境界処理と一致する  
    // -- 範囲外への書き込みは実行されない
    uint x = DTid.x;
    uint y = DTid.y;
    
    g_Output[uint2(x, y)] =
    g_WaveConstant0 * g_PrevSolInput[uint2(x, y)].x +
    g_WaveConstant1 * g_CurrSolInput[uint2(x, y)].x +
    g_WaveConstant2 * (
        g_CurrSolInput[uint2(x, y + 1)].x +
        g_CurrSolInput[uint2(x, y - 1)].x +
        g_CurrSolInput[uint2(x + 1, y)].x +
        g_CurrSolInput[uint2(x - 1, y)].x);

}