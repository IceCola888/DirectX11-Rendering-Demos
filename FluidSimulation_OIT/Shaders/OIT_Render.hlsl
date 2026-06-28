#include "Basic.hlsl"


#define MAX_SORTED_PIXELS 8

static FLStaticNode g_SortedPixels[MAX_SORTED_PIXELS];

// 挿入ソートで深度値を大きい順に並べる
void SortPixelInPlace(int numPixels)
{
    FLStaticNode temp;
    for (int i = 1; i < numPixels; ++i)
    {
        for (int j = i - 1; j >= 0; --j)
        {
            min16float depthJ = UnpackDepthFrom16(g_SortedPixels[j].data & 0xFFFF); // 低 16 位
            min16float depthJ1 = UnpackDepthFrom16(g_SortedPixels[j + 1].data & 0xFFFF); // 低 16 位
            if (depthJ < depthJ1)
            {
                temp = g_SortedPixels[j];
                g_SortedPixels[j] = g_SortedPixels[j + 1];
                g_SortedPixels[j + 1] = temp;
            }
            else
            {
                break;
            }
        }
    }
}


// 単一の三角形でNDC空間全体をカバーする
// (-1, 1)________ (3, 1)
//        |   |  /
// (-1,-1)|___|/ (1, -1)   
//        |  /
// (-1,-3)|/      
void OIT_Render_VS(uint vertexID : SV_VertexID,
        out float4 posH : SV_Position,
        out float2 texcoord : TEXCOORD)
{
    float2 grid = float2((vertexID << 1) & 2, vertexID & 2);
    float2 xy = grid * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f);
    texcoord = grid * float2(1.0f, 1.0f);
    posH = float4(xy, 1.0f, 1.0f);
}

float4 OIT_Render_PS(float4 posH : SV_Position) : SV_Target
{
    // 現在位置の背景色を取得
    float4 currColor = g_BackGround.Load(int3(posH.xy, 0));
    
    // 現在のピクセル位置に対応するリストの長さを取得する
    uint2 vPos = (uint2) posH.xy;
    int startOffsetAddress = 4 * (g_FrameWidth * vPos.y + vPos.x);
    int numPixels = 0;
    uint offset = g_StartOffsetBuffer.Load(startOffsetAddress);
    
    FLStaticNode element;
    
    // リスト内の全ノードを走査して取得する
    while (offset != 0xFFFFFFFF)
    {
        // 現在のインデックスに基づいてピクセルを取得する
        element = g_FLBuffer[offset];
        // ピクセルを一時的な配列にコピーする
        g_SortedPixels[numPixels++] = element;
        // 次のノードのインデックスを取得（最大MAX_SORTED_PIXELS個まで）
        offset = (numPixels >= MAX_SORTED_PIXELS) ?
        0xFFFFFFFF : element.next;
    }
    
    // 取得したピクセルフラグメントを深度値に基づいて降順に並べ替える
    SortPixelInPlace(numPixels);
    
    // ソースアルファとその逆を使ったブレンドを行う（SrcAlpha-InvSrcAlpha）
    for (int i = 0; i < numPixels; ++i)
    {
        float4 pixelColor = UnpackColorFromMinUInt(g_SortedPixels[i].data >> 16);
        currColor.xyz = lerp(currColor.xyz, pixelColor.xyz, pixelColor.w);
    }
    
    return currColor;
}