#include "PostProcess.hlsl"

// 線形RGBカラーを輝度に変換
float3 RGB2Gray(float3 color)
{
    return dot(color, float3(0.212671f, 0.715160f, 0.072169f));
}

[numthreads(16, 16, 1)]
void Sobel_CS(int3 DTid : SV_DispatchThreadID)
{
    // 現在の処理対象ピクセルとその周囲8ピクセルを取得
    float4 colors[3][3];
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            int2 xy = DTid.xy + int2(-1 + j, -1 + i);
            colors[i][j] = g_Input[xy];
        }

    }

    // 各カラー成分にSobel演算を適用し、x方向の勾配を近似
    float4 Gx = -1.0f * colors[0][0] - 2.0f * colors[1][0] - 1.0f * colors[2][0] +
        1.0f * colors[0][2] + 2.0f * colors[1][2] + 1.0f * colors[2][2];
    
    // 各カラー成分にSobel演算を適用し、y方向の勾配を近似
    float4 Gy = -1.0f * colors[2][0] - 2.0f * colors[2][1] - 1.0f * colors[2][2] +
        1.0f * colors[0][0] + 2.0f * colors[0][1] + 1.0f * colors[0][2];
    
    // 勾配ベクトルは (Gx, Gy)  
    // 各色チャンネルに対して勾配の大きさを計算し、最大の変化量を検出する
    float4 mag = sqrt(Gx * Gx + Gy * Gy);
    
    // 急な勾配は黒、緩やかな領域は白で描画
    mag = 1.0f - float4(saturate(RGB2Gray(mag.xyz)), 0.0f);
    
    g_Output[DTid.xy] = mag;
    
}