
#ifndef ParticleData_HLSL
#define ParticleData_HLSL

struct Particle
{
    float3 pos; 
    float time; // Live Time
    float3 vel; 
    uint type;  // Particle Type
};

cbuffer TransformParticleData : register(b0)
{
    matrix g_WorldView;
    matrix g_Proj;
}

cbuffer SimulationData : register(b1)
{
    float4 g_ConsumerPos;   // 重力の発生源となる位置ベクトル
    float4 g_EmitterPos;    // エミッターの位置
    float4 g_RandomVector;
    float g_TimeFactors;    
   
}

cbuffer UpdateParticleData : register(b2)
{

    uint g_numParticles;
    uint g_pad;
    uint g_pad1;
    uint g_pad2;

}

static const float s_G = 10.0f;
static const float s_m1 = 10.0f;
static const float s_m2 = 500.0f;
static const float s_m1m2 = s_m1 * s_m2;
static const float s_eventHorizon = 1.0f; // ブラックホールの発動閾値


static const float3 s_directionUpFire[8] =
{
    normalize(float3(0.2f, 1.0f, 0.2f)),
    normalize(float3(-0.2f, 1.0f, 0.2f)),
    normalize(float3(-0.2f, 1.0f,-0.2f)),
    normalize(float3(0.2f, 1.0f, -0.2f)),
    
    normalize(float3(0.3f, 1.0f, 0.0f)),
    normalize(float3(-0.3f, 1.0f, 0.0f)),
    normalize(float3(0.0f, 1.0f, 0.3f)),
    normalize(float3(0.0f, 1.0f, -0.3f)),

};

static const float3 s_direction[8] =
{
    normalize(float3(1.0f, 1.0f, 1.0f)),
	normalize(float3(-1.0f, 1.0f, 1.0f)),
	normalize(float3(-1.0f, -1.0f, 1.0f)),
	normalize(float3(1.0f, -1.0f, 1.0f)),
    
	normalize(float3(1.0f, 1.0f, -1.0f)),
	normalize(float3(-1.0f, 1.0f, -1.0f)),
	normalize(float3(-1.0f, -1.0f, -1.0f)),
	normalize(float3(1.0f, -1.0f, -1.0f)),
};

static const float scale = 1.0f;
static const float4 s_positions[4] =
{
    float4(-scale, scale, 0.0f, 0.0f),
    float4(scale, scale, 0.0f, 0.0f),
    float4(-scale, -scale, 0.0f, 0.0f),
    float4(scale, -scale, 0.0f, 0.0f)
};

static const float2 s_texcoords[4] =
{
    float2(0.0f, 1.0f),
    float2(1.0f, 1.0f),
    float2(0.0f, 0.0f),
    float2(1.0f, 0.0f)
};

#endif
