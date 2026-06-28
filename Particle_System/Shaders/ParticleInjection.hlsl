#include "ParticleData.hlsl"


AppendStructuredBuffer<Particle> g_CurrentBuffer : register(u0);
ConsumeStructuredBuffer<Particle> g_DeadList : register(u1);

[numthreads(8, 1, 1)]
void CS_Inject(uint3 GTid : SV_GroupThreadID)
{

    Particle p = g_DeadList.Consume();
    
    /// 現在のエミッター位置を基にパーティクルの位置を初期化する
    p.pos = g_EmitterPos.xyz;
    
    // ランダム反射ベクトルでパーティクルの初期速度を決定
    // p.vel = float3(0.0f, 1.0f, 0.0f);
    p.vel = reflect(s_directionUpFire[GTid.x], g_RandomVector.xyz);
    
    p.time = 0.0f;
    p.type = 0;
    
    g_CurrentBuffer.Append(p);
    


}
