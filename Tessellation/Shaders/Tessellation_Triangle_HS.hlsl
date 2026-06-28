#include "Tessellation.hlsli"

// テセレーション領域を三角形に設定
[domain("tri")]
// サーフェステセレーションの分割モードを指定  
// 新しい頂点の追加や削除は切り上げ関数（例：3.25 → 4）に基づいて行われる
[partitioning("integer")]
// テセレーションで生成された三角形の頂点の回転順序
[outputtopology("triangle_cw")]
// Hullシェーダーの実行回数。各実行で1つの制御点を出力  
// システム値 SV_OutputControlPointID は
// 現在の実行が出力する制御点のインデックスを示す
[outputcontrolpoints(3)]
// 定数Hullシェーダー関数の名前を指定する文字列
[patchconstantfunc("TriConstantHS")]

float3 HS(InputPatch<VertexOut, 3> patch,
          uint i : SV_OutputControlPointID,
          uint patchId : SV_PrimitiveID) : POSITION
{
    return patch[i].posL;
}