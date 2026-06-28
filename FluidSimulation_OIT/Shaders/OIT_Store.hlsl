#include "Basic.hlsl"

// 静的リストを構築  
// 早期Z/ステンシルテストを強制有効化して、不必要なノード生成を防ぐ
[earlydepthstencil]
void OIT_Store_PS(VertexPosHWNormalTex pIn)
{
    float4 texColor = g_DiffuseMap.Sample(g_SamLinearWrap, pIn.tex);
    // アルファカットで無効なピクセルの処理をスキップ
    clip(texColor.a - 0.1f);
    
    pIn.normalW = normalize(pIn.normalW);

    // 頂点から視点へのベクトルと距離を求める
    float3 toEyeW = normalize(g_EyePosW - pIn.posW);
    float distToEye = distance(g_EyePosW, pIn.posW);

    float4 ambient = float4(0.0f, 0.0f, 0.0f, 0.0f);
    float4 diffuse = float4(0.0f, 0.0f, 0.0f, 0.0f);
    float4 spec = float4(0.0f, 0.0f, 0.0f, 0.0f);
    float4 A = float4(0.0f, 0.0f, 0.0f, 0.0f);
    float4 D = float4(0.0f, 0.0f, 0.0f, 0.0f);
    float4 S = float4(0.0f, 0.0f, 0.0f, 0.0f);
    int i;

    [unroll]
    for (i = 0; i < 5; ++i)
    {
        ComputeDirectionalLight(g_Material, g_DirLight[i], pIn.normalW, toEyeW, A, D, S);
        ambient += A;
        diffuse += D;
        spec += S;
    }
        
    [unroll]
    for (i = 0; i < 5; ++i)
    {
        ComputePointLight(g_Material, g_PointLight[i], pIn.posW, pIn.normalW, toEyeW, A, D, S);
        ambient += A;
        diffuse += D;
        spec += S;
    }

    [unroll]
    for (i = 0; i < 5; ++i)
    {
        ComputeSpotLight(g_Material, g_SpotLight[i], pIn.posW, pIn.normalW, toEyeW, A, D, S);
        ambient += A;
        diffuse += D;
        spec += S;
    }
  
    float4 litColor = texColor * (ambient + diffuse) + spec;

    [flatten]
    if (g_FogEnabled)
    {
        // 0.0f〜1.0fの範囲に制限する
        float fogLerp = saturate((distToEye - g_FogStart) / g_FogRange);
        // フォグ色と光の色を線形補間する
        litColor = lerp(litColor, g_FogColor, fogLerp);
    }

    litColor.a = texColor.a * g_Material.diffuse.a;
    litColor = saturate(litColor);
    
    // 現在のピクセル数を取得し、カウンターをインクリメント
    uint pixelCount = g_FLBufferRW.IncrementCounter();
    
    // StartOffsetBufferで値をスワップ
    uint2 vPos = (uint2) pIn.posH.xy;
    uint startOffsetAddress = 4 * (g_FrameWidth * vPos.y + vPos.x);
    uint oldStartOffset;
    g_StartOffsetBufferRW.InterlockedExchange(
        startOffsetAddress, pixelCount, oldStartOffset);
    
    // フラグメントおよびリンクバッファに新規ノードを追加する
    FLStaticNode node;
    // PackTo -> R8G8B8A8
    node.data = PackColorTo16(litColor) << 16;
    node.data += PackDepthTo16(pIn.posH.z);
    node.next = oldStartOffset;
 
    g_FLBufferRW[pixelCount] = node;

}