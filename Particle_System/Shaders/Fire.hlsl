#ifndef FIRE_HLSL
#define FIRE_HLSL

#include "Particle.hlsl"


struct VertexOut
{
    float3 posW : POSITION;
    float2 sizeW : SIZE;
    float4 color : COLOR;
    uint type : TYPE;
};

struct GeoOut
{
    float4 posH : SV_position;
    float4 color : COLOR;
    float2 tex : TEXCOORD;
};

VertexOut VS(VertexParticle vIn)
{
    VertexOut vOut;
    
    float t = vIn.age;
    
    // 加速度
    vOut.posW = 0.5f * t * t * g_AccelW + t * vIn.initialVelW + vIn.initialPosW;
    
    // 時間に応じて色が薄くなる
    float opacity = 1.0f - smoothstep(0.0f, 1.0f, t / 1.0f);
    vOut.color = float4(1.0f, 1.0f, 1.0f, opacity);
    
    vOut.sizeW = vIn.sizeW;
    vOut.type = vIn.type;
    
    return vOut;
    
}

[maxvertexcount(4)]
void GS(point VertexOut gIn[1], inout TriangleStream<GeoOut> output)
{
    
    if (gIn[0].type != PT_EMITTER)
    {
        //
        // ビルボードの準備
        //
        float3 look = normalize(g_EyePosW.xyz - gIn[0].posW);
        float3 right = normalize(cross(float3(0.0f, 1.0f, 0.0f), look));
        float3 up = cross(look, right);
        
        //
        // WorldSpace四角形
        //
        float halfWidth = 0.5f * gIn[0].sizeW.x;
        float halfHeight = 0.5f * gIn[0].sizeW.y;
        
        float4 v[4];
        v[0] = float4(gIn[0].posW + halfWidth * right - halfHeight * up, 1.0f);
        v[1] = float4(gIn[0].posW + halfWidth * right + halfHeight * up, 1.0f);
        v[2] = float4(gIn[0].posW - halfWidth * right - halfHeight * up, 1.0f);
        v[3] = float4(gIn[0].posW - halfWidth * right + halfHeight * up, 1.0f);
        
        //
        // 四辺形の頂点をワールド空間からクリップ空間へ変換
        //
        GeoOut gOut;
        [unroll]
        for (int i = 0; i < 4; ++i)
        {
            gOut.posH = mul(v[i], g_ViewProj);
            gOut.tex = float2((float) (i % 2), 1.0f - (i / 2));
            gOut.color = gIn[0].color;
            output.Append(gOut);
        }
    }
}

float4 PS(GeoOut pIn) : SV_Target
{
    return g_TextureInput.Sample(g_SamLinear, pIn.tex) * pIn.color;
}

VertexParticle SO_VS(VertexParticle vIn)
{
    return vIn;
}

[maxvertexcount(2)]
void SO_GS(point VertexParticle gIn[1], inout PointStream<VertexParticle> output)
{
    gIn[0].age += g_TimeStep;
    
    if (gIn[0].type == PT_EMITTER)
    {
        // 新しいパーティクルを発射するタイミングかどうかを判定
        if (gIn[0].age > g_EmitInterval)
        {
            float3 vRandom = RandUnitVec3(0.0f);
            vRandom.x *= 0.5f;
            vRandom.z *= 0.5f;
            
            VertexParticle p;
            p.initialPosW = g_EmitPosW.xyz;
            p.initialVelW = 4.0f * vRandom;
            p.sizeW = float2(3.0f, 3.0f);
            p.age = 0.0f;
            p.type = PT_PARTICLE;
            
            output.Append(p);
            
            // 次の発射に備えて時間をリセットする
            gIn[0].age = 0.0f;
        }
        
        output.Append(gIn[0]);
    }
    else
    {
        // パーティクル数を制限するための特定条件  
        // 制限条件はパーティクルシステムの種類によって異なる
        if (gIn[0].age <= g_AliveTime)
            output.Append(gIn[0]);
    }
}

#endif