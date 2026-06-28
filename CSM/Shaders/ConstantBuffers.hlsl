#ifndef CONSTANTBUFFERS_HLSL
#define CONSTANTBUFFERS_HLSL

cbuffer CBChangesEveryInstanceDrawing : register(b0)
{
    matrix g_World;
    matrix g_WorldView;
    
    matrix g_WorldViewProj;
    matrix g_WorldInvTranspose;
}

cbuffer CBCascadedShadow : register(b1)
{
    matrix g_ShadowView;
    float4 g_CascadeOffset[8];  // ShadowPT行列の平行移動量
    float4 g_CascadeScale[8];   // ShadowPT行列のスケーリング量
    int g_VisualizeCascades;    // 1: カスケードごとに色を変えて可視化、0: 通常のシャドウ描画
    int g_PCFBlurForLoopStart;  // PCFブラーのループ開始値。5x5カーネルでは-2
    int g_PCFBlurForLoopEnd;    // PCFブラーのループ終了値。5x5カーネルでは3
    int g_16BitShadow;          // 16 or 32 bit ShadowMap
    
    // Map-based Selection手法で使用。影の有効範囲内のピクセルを制限するため
    // 境界がない場合、Minは0、Maxは1になる
    float g_MinBorderPadding;   // (kernelSize / 2) / (float)shadowSize
    float g_MaxBorderPadding;   // 1.0f - (kernelSize / 2) / (float)shadowSize
    float g_PCFDepthBias;       // シャドウのアーティファクト対策の深度バイアス。PCF使用時に悪化しやすい
    float g_CascadeBlendArea;   // カスケード間のオーバーラップを補間するためのブレンド領域
    
    float g_TexelSize;          // シャドウマップにおける1ピクセルのサイズ
    float3 g_LightDir;          // Light方向
    
    
    float g_LightBleedingReduction;     // VSMにおけるライトリークを抑える係数
    float g_MagicPower;                 // ライトリーク抑制のための指数
    float g_EvsmPosExp;                 // EVSMで使用する正の指数項
    float g_EvsmNegExp;                 // EVSMで使用する負の指数項
    
    float4 g_CascadeFrustumsEyeSpaceDepthsFloat[2];     // 各カスケードの遠平面のZ値（視点空間）。これによりカスケードを分割する
    float4 g_CascadeFrustumsEyeSpaceDepthsFloat4[8];    // float4形式で余分なスペースを使って配列ループに対応。yzw成分は未使用
}


#endif