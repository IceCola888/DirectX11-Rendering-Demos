#include "ParticleData.hlsl"

// 相互に更新を行うための2つのバッファ
AppendStructuredBuffer<Particle> g_NewBuffer : register(u0);
ConsumeStructuredBuffer<Particle> g_CurrentBuffer : register(u1);
AppendStructuredBuffer<Particle> g_DeadList : register(u2);

[numthreads(512, 1, 1)]
void CS_Update(uint3 DTid : SV_DispatchThreadID)
{
    uint myID = DTid.x + DTid.y * 512 + DTid.z * 512 * 512;

    if (myID < g_numParticles)
    {
    
        // パーティクルを1つ取り出す
        Particle p = g_CurrentBuffer.Consume();
        
        // パーティクルから重力源へのベクトル
        float3 d = g_ConsumerPos.xyz - p.pos;
        float r = length(d);
        float3 force = (s_G * s_m1m2 / (r * r)) * normalize(d);
        
        // v = v0 + a*t
        p.vel = p.vel + (force / s_m1) * g_TimeFactors;

        // s = v*t パーティクルの位置を更新する
        p.pos += p.vel * g_TimeFactors;
        
        // パーティクルの生存時間を更新する  
        p.time = p.time + g_TimeFactors;
        
        // ブラックホールからの距離が閾値以上、かつ寿命が一定未満の場合のみ更新継続
        if ((r > s_eventHorizon) && (p.time < 1.0f))
        {
            g_NewBuffer.Append(p);
        }
        else
        {
            g_DeadList.Append(p);
        }
    
    }
}