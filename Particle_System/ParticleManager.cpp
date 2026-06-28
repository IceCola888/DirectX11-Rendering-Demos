#include "ParticleManager.h"
#include <Vertex.h>
#include <XUtil.h>
#include <DXTrace.h>

float ParticleManager::GetAge() const
{
    return m_Age;
}

void ParticleManager::SetEmitPos(const DirectX::XMFLOAT3& emitPos)
{
    m_EmitPos = emitPos;
}

void ParticleManager::SetEmitDir(const DirectX::XMFLOAT3& emitDir)
{
    m_EmitDir = emitDir;
}

void ParticleManager::SetEmitInterval(float t)
{
    m_EmitInterval = t;
}

void ParticleManager::SetAliveTime(float t)
{
    m_AliveTime = t;
}

void ParticleManager::SetAcceleration(const DirectX::XMFLOAT3& accel)
{
    m_Accel = accel;
}

void ParticleManager::InitResource(ID3D11Device* device, uint32_t maxParticles)
{
    m_MaxParticles = maxParticles;

    // パーティクルシステムの生成に使用するバッファを作成  
    // 初期パーティクルはタイプ0かつ寿命0で開始する
    ParticleEffect::VertexParticle p{};
    p.age = 0.0f;
    p.type = 0;
    CD3D11_BUFFER_DESC bufferDesc(sizeof(ParticleEffect::VertexParticle),
        D3D11_BIND_VERTEX_BUFFER);
    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = &p;
    HR(device->CreateBuffer(&bufferDesc, &initData, m_pInitVB.GetAddressOf()));

    // ストリーム出力＆描画用のPing-Pongバッファを生成
    bufferDesc.BindFlags |= D3D11_BIND_STREAM_OUTPUT;
    bufferDesc.ByteWidth = sizeof(ParticleEffect::VertexParticle) * m_MaxParticles;
    HR(device->CreateBuffer(&bufferDesc, nullptr, m_pDrawVB.GetAddressOf()));

    HR(device->CreateBuffer(&bufferDesc, nullptr, m_pStreamOutVB.GetAddressOf()));
}

void ParticleManager::SetTextureInput(ID3D11ShaderResourceView* textureInput)
{
    m_pTextureInputSRV = textureInput;
}

void ParticleManager::SetTextureRandom(ID3D11ShaderResourceView* randomTexSRV)
{
    m_pTextureRanfomSRV = randomTexSRV;
}

void ParticleManager::Reset()
{
    m_FirstRun = true;
    m_Age = 0.0f;
}

void ParticleManager::Update(float dt, float gameTime)
{
    m_GameTime = gameTime;
    m_TimeStep = dt;

    m_Age += dt;
}

void ParticleManager::Draw(ID3D11DeviceContext* deviceContext, ParticleEffect& effect)
{
    effect.SetGameTime(m_GameTime);
    effect.SetTimeStep(m_TimeStep);
    effect.SetEmitPos(m_EmitPos);
    effect.SetEmitDir(m_EmitDir);
    effect.SetAcceleration(m_Accel);
    effect.SetEmitInterval(m_EmitInterval);
    effect.SetAliveTime(m_AliveTime);
    effect.SetTextureInput(m_pTextureInputSRV.Get());
    effect.SetTextureRandom(m_pTextureRanfomSRV.Get());

    // ******************
    // ストリーム出力
    //
    // 初回実行時は初期頂点バッファを使用  
    // それ以外の場合は現在の全パーティクルを保持している頂点バッファを使用
    effect.RenderToVertexBuffer(deviceContext,
        m_FirstRun ? m_pInitVB.Get() : m_pDrawVB.Get(),
        m_pStreamOutVB.Get(),
        m_FirstRun);
    // DrawAutoに設定
    m_FirstRun = 0;

    // 頂点バッファのPing-Pong交換を行う  
    m_pDrawVB.Swap(m_pStreamOutVB);

    // ******************
    // ストリーム出力された頂点を使ってパーティクルを描画する
    //
    auto inputData = effect.SetRenderDefault();
    deviceContext->IASetPrimitiveTopology(inputData.topology);
    deviceContext->IASetInputLayout(inputData.pInputLayout);
    deviceContext->IASetVertexBuffers(0, 1, m_pDrawVB.GetAddressOf(), &inputData.stride, &inputData.offset);
    effect.Apply(deviceContext);
    deviceContext->DrawAuto();
}

void ParticleManager::SetDebugObjectName(const std::string& name)
{
#if (defined(DEBUG) || defined(_DEBUG)) && (GRAPHICS_DEBUGGER_OBJECT_NAME)
    ::SetDebugObjectName(m_pInitVB.Get(), name + ".InitVB");
    ::SetDebugObjectName(m_pStreamOutVB.Get(), name + ".StreamVB");
    ::SetDebugObjectName(m_pDrawVB.Get(), name + ".DrawVB");
#else
    UNREFERENCED_PARAMETER(name);
#endif
}