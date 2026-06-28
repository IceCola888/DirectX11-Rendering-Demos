#include "Effects.h"
#include <XUtil.h>
#include <DXTrace.h>
#include <EffectHelper.h>
#include <random>

using namespace DirectX;

# pragma warning(disable: 26812)

class InstancedParticleEffect::Impl
{
public:
    // コンストラクタを明示的に指定する必要があります
    Impl() {}
    ~Impl() = default;

public:
    template<class T>
    using ComPtr = Microsoft::WRL::ComPtr<T>;

    std::unique_ptr<EffectHelper> m_pEffectHelper;

    std::shared_ptr<IEffectPass> m_pCurrEffectPass;

    XMFLOAT4X4 m_World{}, m_View{}, m_Proj{};
};


InstancedParticleEffect::InstancedParticleEffect()
{
    pImpl = std::make_unique<InstancedParticleEffect::Impl>();
}

InstancedParticleEffect::~InstancedParticleEffect()
{
}



InstancedParticleEffect::InstancedParticleEffect(InstancedParticleEffect&& moveFrom) noexcept
{
    this->pImpl.swap(moveFrom.pImpl);
}

InstancedParticleEffect& InstancedParticleEffect::operator=(InstancedParticleEffect&& moveFrom) noexcept
{
    this->pImpl.swap(moveFrom.pImpl);
    return *this;
}

bool InstancedParticleEffect::InitAll(ID3D11Device* device)
{
    if (!device)
        return false;

    if (!RenderStates::IsInit())
        throw std::exception("RenderStates need to be initialized first!");

    pImpl->m_pEffectHelper = std::make_unique<EffectHelper>();

    Microsoft::WRL::ComPtr<ID3DBlob> blob;

    pImpl->m_pEffectHelper->SetBinaryCacheDirectory(L"Shaders\\Cache", true);
    // ******************
    // CreateComputeShader
    //
    HR(pImpl->m_pEffectHelper->CreateShaderFromFile("ParticleUpdate",
        L"Shaders\\ParticleUpdate.hlsl", device, "CS_Update",
        "cs_5_0", nullptr, blob.GetAddressOf()));

    HR(pImpl->m_pEffectHelper->CreateShaderFromFile("ParticleInjection",
        L"Shaders\\ParticleInjection.hlsl", device, "CS_Inject",
        "cs_5_0", nullptr, blob.GetAddressOf()));

    EffectPassDesc passDesc;
    passDesc.nameCS = "ParticleUpdate";
    HR(pImpl->m_pEffectHelper->AddEffectPass("CS_Update", device, &passDesc));

    passDesc.nameCS = "ParticleInjection";
    HR(pImpl->m_pEffectHelper->AddEffectPass("CS_Inject", device, &passDesc));

    // ******************
    // Create Shaders
    //
    HR(pImpl->m_pEffectHelper->CreateShaderFromFile("Particle_VS", L"Shaders\\ParticleRender.hlsl",
        device, "Particle_VS", "vs_5_0", nullptr, blob.ReleaseAndGetAddressOf()));
    HR(pImpl->m_pEffectHelper->CreateShaderFromFile("Particle_GS", L"Shaders\\ParticleRender.hlsl",
        device, "Particle_GS", "gs_5_0", nullptr, blob.ReleaseAndGetAddressOf()));
    HR(pImpl->m_pEffectHelper->CreateShaderFromFile("Particle_PS", L"Shaders\\ParticleRender.hlsl",
        device, "Particle_PS", "ps_5_0", nullptr, blob.ReleaseAndGetAddressOf()));

    passDesc.nameVS = "Particle_VS";
    passDesc.nameGS = "Particle_GS";
    passDesc.namePS = "Particle_PS";
    passDesc.nameCS = "";
    HR(pImpl->m_pEffectHelper->AddEffectPass("Particle_Render", device, &passDesc));
    pImpl->m_pEffectHelper->SetSamplerStateByName("g_Sam", RenderStates::SSLinearWrap.Get());

    pImpl->m_pEffectHelper->SetDebugObjectName("InsFireEffect");

    return true;
}

void XM_CALLCONV InstancedParticleEffect::SetWorldMatrix(DirectX::FXMMATRIX W)
{
    XMStoreFloat4x4(&pImpl->m_World, W);
}

void XM_CALLCONV InstancedParticleEffect::SetViewMatrix(DirectX::FXMMATRIX V)
{
    XMStoreFloat4x4(&pImpl->m_View, V);
}

void XM_CALLCONV InstancedParticleEffect::SetProjMatrix(DirectX::FXMMATRIX P)
{
    XMStoreFloat4x4(&pImpl->m_Proj, P);
}

void InstancedParticleEffect::SetParticleTexture(ID3D11ShaderResourceView* textureInput)
{
    pImpl->m_pEffectHelper->SetShaderResourceByName("g_ParticleTexture", textureInput);
}

void InstancedParticleEffect::SetTransformMatrix()
{
    XMMATRIX W = XMLoadFloat4x4(&pImpl->m_World);
    XMMATRIX V = XMLoadFloat4x4(&pImpl->m_View);
    XMMATRIX P = XMLoadFloat4x4(&pImpl->m_Proj);

    V = XMMatrixTranspose(V);
    P = XMMatrixTranspose(P);

    pImpl->m_pEffectHelper->GetConstantBufferVariable("g_WorldView")->SetFloatMatrix(4, 4, (FLOAT*)&V);
    pImpl->m_pEffectHelper->GetConstantBufferVariable("g_Proj")->SetFloatMatrix(4, 4, (FLOAT*)&P);

}

void InstancedParticleEffect::SetConsumerPosition(const DirectX::XMFLOAT4& pos)
{
    pImpl->m_pEffectHelper->GetConstantBufferVariable("g_ConsumerPos")->SetFloatVector(4, (FLOAT*)&pos);
}

void InstancedParticleEffect::SetEmitterPosition(const DirectX::XMFLOAT4& pos)
{
    pImpl->m_pEffectHelper->GetConstantBufferVariable("g_EmitterPos")->SetFloatVector(4, (FLOAT*)&pos);
}

void InstancedParticleEffect::SetTimeFactor(const float factor)
{
    pImpl->m_pEffectHelper->GetConstantBufferVariable("g_TimeFactors")->SetFloat(factor);
}


void InstancedParticleEffect::InitParticle(ID3D11DeviceContext* deviceContext, ID3D11UnorderedAccessView* currBuffer, ID3D11UnorderedAccessView* newBuffer, ID3D11UnorderedAccessView* deadList, uint32_t deadListCount)
{

    pImpl->m_pCurrEffectPass = pImpl->m_pEffectHelper->GetEffectPass("CS_Update");

    uint32_t num = 512;
    pImpl->m_pEffectHelper->SetUnorderedAccessBySlot(0, currBuffer, 0);
    pImpl->m_pEffectHelper->SetUnorderedAccessBySlot(1, newBuffer, 0);
    pImpl->m_pEffectHelper->SetUnorderedAccessBySlot(2, deadList, &deadListCount);

    pImpl->m_pCurrEffectPass->Apply(deviceContext);

    deviceContext->Dispatch(1, 1, 1);

    // Clear
    ID3D11UnorderedAccessView* nullUAVs[]{ nullptr };
    deviceContext->CSSetUnorderedAccessViews(0, 1, nullUAVs, nullptr);
    deviceContext->CSSetUnorderedAccessViews(1, 1, nullUAVs, nullptr);
    deviceContext->CSSetUnorderedAccessViews(2, 1, nullUAVs, nullptr);

}

void InstancedParticleEffect::UpdateParticle(ID3D11DeviceContext* deviceContext, ID3D11Buffer* dstCbuffer, ID3D11Buffer* renderBuffer, ID3D11UnorderedAccessView* currBuffer, ID3D11UnorderedAccessView* newBuffer, ID3D11UnorderedAccessView* deadList, uint32_t num)
{
    pImpl->m_pCurrEffectPass = pImpl->m_pEffectHelper->GetEffectPass("CS_Update");

    // 先ほど生成に使用したAppendBufferを、ConsumeBufferとしてスロット1にバインドする
    pImpl->m_pEffectHelper->SetUnorderedAccessBySlot(1, currBuffer);
    // 新しいバッファをスロット0にバインド  
    pImpl->m_pEffectHelper->SetUnorderedAccessBySlot(0, newBuffer);
    // 死亡したパーティクルを収集する
    pImpl->m_pEffectHelper->SetUnorderedAccessBySlot(2, deadList);

    pImpl->m_pCurrEffectPass->Apply(deviceContext);
    deviceContext->CSSetConstantBuffers(2, 1, &dstCbuffer);
    deviceContext->CopyStructureCount(dstCbuffer, 0, currBuffer);
    deviceContext->CopyStructureCount(renderBuffer, 0, currBuffer);
    deviceContext->Dispatch(1, 1, 1);

    // Clear
    ID3D11UnorderedAccessView* nullUAVs[]{ nullptr };
    deviceContext->CSSetUnorderedAccessViews(0, 1, nullUAVs, nullptr);
    deviceContext->CSSetUnorderedAccessViews(1, 1, nullUAVs, nullptr);
    deviceContext->CSSetUnorderedAccessViews(2, 1, nullUAVs, nullptr);

}

void InstancedParticleEffect::InjectParticle(ID3D11DeviceContext* deviceContext, ID3D11UnorderedAccessView* currBuffer, ID3D11UnorderedAccessView* deadList)
{
    pImpl->m_pCurrEffectPass = pImpl->m_pEffectHelper->GetEffectPass("CS_Inject");

    std::mt19937 randEngine;
    randEngine.seed(std::random_device()());
    std::uniform_real_distribution<float> randF(-1.0f, 1.0f);
    DirectX::XMFLOAT4 randomVec = XMFLOAT4(randF(randEngine), randF(randEngine), randF(randEngine), 0.0f);
    pImpl->m_pEffectHelper->GetConstantBufferVariable("g_RandomVector")->SetFloatVector(4, reinterpret_cast<const float*>(&randomVec));

    pImpl->m_pEffectHelper->SetUnorderedAccessBySlot(0, currBuffer);
    pImpl->m_pEffectHelper->SetUnorderedAccessBySlot(1, deadList);

    pImpl->m_pCurrEffectPass->Apply(deviceContext);
    deviceContext->Dispatch(1, 1, 1);

    // Clear
    ID3D11UnorderedAccessView* nullUAVs[]{ nullptr };
    deviceContext->CSSetUnorderedAccessViews(1, 1, nullUAVs, nullptr);
    deviceContext->CSSetUnorderedAccessViews(0, 1, nullUAVs, nullptr);
}

void InstancedParticleEffect::RenderParticle(ID3D11DeviceContext* deviceContext, ID3D11Buffer* renderBuffer, ID3D11ShaderResourceView* srv)
{
    ID3D11UnorderedAccessView* nullUAVs[]{ nullptr };
    deviceContext->CSSetUnorderedAccessViews(0, 1, nullUAVs, nullptr);
    deviceContext->CSSetUnorderedAccessViews(1, 1, nullUAVs, nullptr);

    pImpl->m_pCurrEffectPass = pImpl->m_pEffectHelper->GetEffectPass("Particle_Render");

    pImpl->m_pCurrEffectPass->Apply(deviceContext);

    deviceContext->OMSetDepthStencilState(RenderStates::DSSNoDepthWrite.Get(), 0);
    deviceContext->OMSetBlendState(RenderStates::BSAdditive.Get(), nullptr, 0xFFFFFFFF);
    deviceContext->IASetInputLayout(nullptr);
    deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);


    deviceContext->VSSetShaderResources(0, 1, &srv);
    deviceContext->DrawInstancedIndirect(renderBuffer, 0);


    ID3D11ShaderResourceView* nullSRV[] = { nullptr };
    deviceContext->VSSetShaderResources(0, 1, nullSRV);


}

void InstancedParticleEffect::Apply(ID3D11DeviceContext* deviceContext)
{

    if (pImpl->m_pCurrEffectPass)
        pImpl->m_pCurrEffectPass->Apply(deviceContext);
}