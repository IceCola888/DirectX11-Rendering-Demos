#include "PostProcess.hlsl"

groupshared float4 g_Cache[CacheSize];

[numthreads(N, 1, 1)]
void Blur_Horz_CS(int3 GTid : SV_GroupThreadID,
                  int3 DTid : SV_DispatchThreadID)
{
    // ローカルスレッドストレージを使って帯域負荷を軽減する
    // N個のピクセルにブラーをかけるには、ブラー半径に応じて
    // N + 2 * BlurRadius 個のピクセルを読み込む必要がある

    // このスレッドグループはN個のスレッドで動作している
    // 追加で2 * BlurRadius個のピクセルを取得するため
    // 2 * BlurRadius個のスレッドがそれぞれ1つ余分に読み込む必要がある
    if (GTid.x < g_BlurRadius)
    {
        // 画像の左端でのサンプリング越えをClampで処理する
        int x = max(DTid.x - g_BlurRadius, 0);
        g_Cache[GTid.x] = g_Input[int2(x, DTid.y)];
    }
    
    uint texWidth, texHeight;
    g_Input.GetDimensions(texWidth, texHeight);
    
    if (GTid.x >= N - g_BlurRadius)
    {
        // 画像の右端でのサンプリング越えをClampで処理する
        int x = min(DTid.x + g_BlurRadius, texWidth - 1);
        g_Cache[GTid.x + 2 * g_BlurRadius] = g_Input[int2(x, DTid.y)];
    }
    
    // データをCacheの対応位置に書き込む  
    // 画像端の越境サンプリングに対してClamp処理を行う
    g_Cache[GTid.x + g_BlurRadius] = g_Input[min(DTid.xy, float2(texWidth, texHeight) - 1)];
    
    // 全スレッドの同期を取る
    GroupMemoryBarrierWithGroupSync();
    
    // ピクセルごとのブレンド開始
    float4 blurColor = float4(0.0f, 0.0f, 0.0f, 0.0f);
    for (int i = -g_BlurRadius; i <= g_BlurRadius; ++i)
    {
        int k = GTid.x + g_BlurRadius + i;
        blurColor += s_Weights[i + g_BlurRadius] * g_Cache[k];
    }
    
    g_Output[DTid.xy] = blurColor;

}


[numthreads(1, N, 1)]
void Blur_Vert_CS(int3 GTid : SV_GroupThreadID,
                  int3 DTid : SV_DispatchThreadID)
{
    // ローカルスレッドストレージを使って帯域の負荷を軽減する
    // N個のピクセルにブラーをかけるには、ブラー半径に応じて
    // N + 2 * BlurRadius のピクセルを読み込む必要がある

    // このスレッドグループはN個のスレッドで動作している
    // 追加の2 * BlurRadiusピクセルを取得するため
    // 2 * BlurRadius個のスレッドがそれぞれ1つ多くピクセルを読み込む
    if (GTid.y < g_BlurRadius)
    {
        // 画像の上端での越境サンプリングをClampで処理する
        int y = max(DTid.y - g_BlurRadius, 0);
        g_Cache[GTid.y] = g_Input[int2(DTid.x, y)];
    }
    
    uint texWidth, texHeight;
    g_Input.GetDimensions(texWidth, texHeight);
    
    if (GTid.y >= N - g_BlurRadius)
    {
        // 画像の右端での越境サンプリングをClampで処理する  
        int y = min(DTid.y + g_BlurRadius, texHeight - 1);
        g_Cache[GTid.y + 2 * g_BlurRadius] = g_Input[int2(DTid.x, y)];
    }
    
    // データをCacheの対応位置に書き込む  
    // 画像端での越境サンプリングをClampで処理する
    g_Cache[GTid.y + g_BlurRadius] = g_Input[min(DTid.xy, float2(texWidth, texHeight) - 1)];
    
    // 全スレッドの同期を取る
    GroupMemoryBarrierWithGroupSync();
    
    // 各ピクセルのブレンドを開始する
    float4 blurColor = float4(0.0f, 0.0f, 0.0f, 0.0f);
    for (int i = -g_BlurRadius; i <= g_BlurRadius; ++i)
    {
        int k = GTid.y + g_BlurRadius + i;
        
        blurColor += s_Weights[i + g_BlurRadius] * g_Cache[k];
    }
    
    g_Output[DTid.xy] = blurColor;
}