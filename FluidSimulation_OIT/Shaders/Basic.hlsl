#include "LightHelper.hlsl"


cbuffer CBChangesEveryInstanceDrawing : register(b0)
{
    matrix g_World;
    matrix g_WorldInvTranspose;
    matrix g_TexTransform;
}

cbuffer CBChangesEveryObjectDrawing : register(b1)
{
    Material g_Material;
}

cbuffer CBChangesEveryFrame : register(b2)
{
    matrix g_ViewProj;
    float3 g_EyePosW;
    float  g_Pad;
}

cbuffer CBDrawingStates : register(b3)
{
    float4 g_FogColor;
    
    int   g_FogEnabled;
    float g_FogStart;
    float g_FogRange;
    int   g_WavesEnabled; 
    
    float  g_GridSpatialStep; 
    float3 g_Pad2;
    
}

cbuffer CBChangesRarely : register(b4)
{
    DirectionalLight g_DirLight[5];
    PointLight g_PointLight[5];
    SpotLight g_SpotLight[5];
}

cbuffer CBFrame : register(b5)
{
    uint  g_FrameWidth; 
    uint3 g_Pad3;
}

struct FLStaticNode
{
    uint data;
    uint next; 
};

struct VertexPosNormalTex
{
    float3 posL     : POSITION;
    float3 normalL  : NORMAL;
    float2 tex      : TEXCOORD;
};

struct VertexPosHWNormalTex
{
    float4 posH     : SV_POSITION;
    float3 posW     : POSITION; 
    float3 normalW  : NORMAL; 
    float2 tex      : TEXCOORD;
};

struct InstancePosNormalTex
{
    float3 posL     : POSITION;
    float3 normalL  : NORMAL;
    float2 tex      : TEXCOORD;
    matrix world    : World;
    matrix worldInvTranspose : WorldInvTranspose;
};


Texture2D g_DiffuseMap : register(t0); 
Texture2D g_DisplacementMap : register(t1); 
StructuredBuffer<FLStaticNode> g_FLBuffer : register(t2);
ByteAddressBuffer g_StartOffsetBuffer : register(t3);
Texture2D g_BackGround : register(t4);


RWStructuredBuffer<FLStaticNode> g_FLBufferRW : register(u1);
RWByteAddressBuffer g_StartOffsetBufferRW : register(u2);

SamplerState g_SamLinearWrap : register(s0);
SamplerState g_SamPointClamp : register(s1);

// 色をパックする
uint PackColorFromFloat4(float4 color)
{
    // 各チャンネルがすべて1.0のカラーを代入すると仮定する
    // uint4 colorUInt4 = color * 255.0f = (255, 255, 255, 255)
    
    // カラー成分を1つのuintにパックする
    // 255       = 00000000 00000000 00000000 11111111
    // 255 << 8  = 00000000 00000000 11111111 00000000
    // 255 << 16 = 00000000 11111111 00000000 00000000
    // 255 << 24 = 11111111 00000000 00000000 00000000
    
    // ビット単位のOR演算でそれらを結合する
    // 結果：11111111 11111111 11111111 11111111
    //       0xFFFFFFFF
    
    uint4 colorUInt4 = (uint4) (color * 255.0f);
    return colorUInt4.r << 24 | (colorUInt4.g << 16) | (colorUInt4.b << 8) | colorUInt4.a;
}

// 色をアンパックする
float4 UnpackColorFromUInt(uint color)
{
    uint4 colorUInt4 = uint4(color >> 24, color >> 16, color >> 8, color) & (0x000000FF);
    return (float4) colorUInt4 / 255.0f;
}

min16uint PackColorTo16(float4 color)
{
    min16uint colorUIntR = (min16uint) (color.r * 31.0f);
    min16uint colorUIntG = (min16uint) (color.g * 63.0f);
    min16uint colorUIntB = (min16uint) (color.b * 31.0f);
  
    min16uint colorUInt = (colorUIntR << 11) | (colorUIntG << 5) | colorUIntB;
    return colorUInt;
}

float4 UnpackColorFromMinUInt(min16uint color)
{
    float colorR = (float) ((color >> 11) & 0x001F) / 31.0f;
    float colorG = (float) ((color >> 5) & 0x003F) / 63.0f;
    float colorB = (float) (color & 0x001F) / 31.0f;

    return float4(colorR, colorG, colorB, 0.5f);
}

min16uint PackDepthTo16(float depth)
{
    min16uint pack = (min16uint) (depth * 65535.0f);
    
    return pack;
}

float UnpackDepthFrom16(min16uint depth)
{
    return float(depth / 65535.0f);
}


VertexPosHWNormalTex Basic_VS(VertexPosNormalTex vIn)
{
    VertexPosHWNormalTex vOut;
    
    // 水の波を描画するときに使う
    if (g_WavesEnabled)
    {
        // [0,1]×[0,1]にマッピングされたUVでサンプリングする
        vIn.posL.y += g_DisplacementMap.SampleLevel(g_SamLinearWrap, vIn.tex, 0.0f).r;
        // 有限差分法で法線を推定する
        float left   = g_DisplacementMap.SampleLevel(g_SamPointClamp, vIn.tex, 0.0f, int2(-1, 0)).r;
        float right  = g_DisplacementMap.SampleLevel(g_SamPointClamp, vIn.tex, 0.0f, int2(1, 0)).r;
        float top    = g_DisplacementMap.SampleLevel(g_SamPointClamp, vIn.tex, 0.0f, int2(0, -1)).r;
        float bottom = g_DisplacementMap.SampleLevel(g_SamPointClamp, vIn.tex, 0.0f, int2(0, 1)).r;
        vIn.normalL = normalize(float3(-right + left, 2.0f * g_GridSpatialStep, bottom - top));
    }
    
    vector posW = mul(float4(vIn.posL, 1.0f), g_World);

    vOut.posW = posW.xyz;
    vOut.posH = mul(posW, g_ViewProj);
    vOut.normalW = mul(vIn.normalL, (float3x3) g_WorldInvTranspose);
    // アドレスモードWRAPで繰り返しを実現する
    vOut.tex = mul(float4(vIn.tex, 0.0f, 1.0f), g_TexTransform).xy;
    
    return vOut;
}

float4 Basic_PS(VertexPosHWNormalTex pIn) : SV_Target
{
    uint texWidth, texHeight;
    g_DiffuseMap.GetDimensions(texWidth, texHeight);
    float4 texColor = float4(1.0f, 1.0f, 1.0f, 1.0f);
    
    if (texWidth > 0 && texHeight > 0)
    {
        // 先にアルファテストを行い、不適切なピクセルの後処理を省略する
        texColor = g_DiffuseMap.Sample(g_SamLinearWrap, pIn.tex);
        clip(texColor.a - 0.1f);
    }
    
    // 法線ベクトルを正規化する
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
    
    // フォグの処理
    [flatten]
    if (g_FogEnabled)
    {
        // 0.0f〜1.0fの範囲に制限する
        float fogLerp = saturate((distToEye - g_FogStart) / g_FogRange);
        // フォグ色と光の色を線形補間する
        litColor = lerp(litColor, g_FogColor, fogLerp);
    }
    
    litColor.a = texColor.a * g_Material.diffuse.a;
    return litColor;
}