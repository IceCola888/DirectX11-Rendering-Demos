#include "Effects.h"
#include <XUtil.h>
#include <RenderStates.h>
#include <EffectHelper.h>
#include <DXTrace.h>
#include <Vertex.h>
#include <TextureManager.h>
#include <ModelManager.h>
#include "LightHelper.h"
#include <DirectXColors.h>

using namespace DirectX;

# pragma warning(disable: 26812)


class BasicEffect::Impl
{
public:
    // コンストラクタを明示的に指定する必要があります
    Impl() {}
    ~Impl() = default;

public:
    template<class T>
    using ComPtr = Microsoft::WRL::ComPtr<T>;

    std::unique_ptr<EffectHelper>    m_pEffectHelper;

    std::shared_ptr<IEffectPass>    m_pCurrEffectPass;
    ComPtr<ID3D11InputLayout>       m_pCurrInputLayout;
    D3D11_PRIMITIVE_TOPOLOGY        m_CurrTopology = D3D11_PRIMITIVE_TOPOLOGY_16_CONTROL_POINT_PATCHLIST;
    ComPtr<ID3D11InputLayout>       m_pVertexPosNormalColorLayout;

    XMFLOAT4X4 m_World{}, m_View{}, m_Proj{};
};

//
// BasicEffect
//

namespace
{
    static BasicEffect* g_pInstance = nullptr;
}

BasicEffect::BasicEffect()
{
    if (g_pInstance)
        throw std::exception("BasicEffect is a singleton!");
    g_pInstance = this;
    pImpl = std::make_unique<BasicEffect::Impl>();
}

BasicEffect::~BasicEffect()
{
}

BasicEffect::BasicEffect(BasicEffect&& moveFrom) noexcept
{
    pImpl.swap(moveFrom.pImpl);
}

BasicEffect& BasicEffect::operator=(BasicEffect&& moveFrom) noexcept
{
    pImpl.swap(moveFrom.pImpl);
    return *this;
}

BasicEffect& BasicEffect::Get()
{
    if (!g_pInstance)
        throw std::exception("BasicEffect needs an instance!");
    return *g_pInstance;
}

bool BasicEffect::InitAll(ID3D11Device* device)
{
    if (!device)
        return false;

    if (!RenderStates::IsInit())
        throw std::exception("RenderStates need to be initialized first!");

    pImpl->m_pEffectHelper = std::make_unique<EffectHelper>();

    Microsoft::WRL::ComPtr<ID3DBlob> blob;

    pImpl->m_pEffectHelper->SetBinaryCacheDirectory(L"Shaders\\Cache", true);

    D3D_SHADER_MACRO surface[]{
    {"SURFACE",""},
    {nullptr,nullptr}
    };

    HR(pImpl->m_pEffectHelper->CreateShaderFromFile("Tessellation_VS", L"Shaders\\Tessellation_VS.hlsl",
        device, "VS", "vs_5_0", nullptr, blob.GetAddressOf()));

    // Create InputLayout
    HR(device->CreateInputLayout(VertexPosNormalColor::GetInputLayout(), ARRAYSIZE(VertexPosNormalColor::GetInputLayout()),
        blob->GetBufferPointer(), blob->GetBufferSize(), pImpl->m_pVertexPosNormalColorLayout.GetAddressOf()));

    HR(pImpl->m_pEffectHelper->CreateShaderFromFile("Tessellation_BezierSurface_HS", L"Shaders\\Tessellation_BezierSurface_HS.hlsl",
        device, "HS", "hs_5_0"));
    HR(pImpl->m_pEffectHelper->CreateShaderFromFile("Tessellation_BezierSurface_DS", L"Shaders\\Tessellation_BezierSurface_DS.hlsl",
        device, "DS", "ds_5_0"));

    HR(pImpl->m_pEffectHelper->CreateShaderFromFile("Tessellation_PS", L"Shaders\\Tessellation_PS.hlsl",
        device, "PS", "ps_5_0", surface));

    EffectPassDesc passDesc;

    passDesc.nameVS = "Tessellation_VS";
    passDesc.nameHS = "Tessellation_BezierSurface_HS";
    passDesc.nameDS = "Tessellation_BezierSurface_DS";
    passDesc.namePS = "Tessellation_PS";
    HR(pImpl->m_pEffectHelper->AddEffectPass("Tessellation_BezierSurface", device, &passDesc));
    pImpl->m_pEffectHelper->GetEffectPass("Tessellation_BezierSurface")->SetRasterizerState(RenderStates::RSWireframe.Get());

#if (defined(DEBUG) || defined(_DEBUG)) && (GRAPHICS_DEBUGGER_OBJECT_NAME)
    SetDebugObjectName(pImpl->m_pVertexPosNormalColorLayout.Get(), "BasicEffect.m_pVertexPosNormalColorLayout");
#endif
    pImpl->m_pEffectHelper->SetDebugObjectName("BasicEffect");

    return true;
}

void XM_CALLCONV BasicEffect::SetWorldMatrix(DirectX::FXMMATRIX W)
{
    XMStoreFloat4x4(&pImpl->m_World, W);
}

void XM_CALLCONV BasicEffect::SetViewMatrix(DirectX::FXMMATRIX V)
{
    XMStoreFloat4x4(&pImpl->m_View, V);
}

void XM_CALLCONV BasicEffect::SetProjMatrix(DirectX::FXMMATRIX P)
{
    XMStoreFloat4x4(&pImpl->m_Proj, P);
}
void XM_CALLCONV BasicEffect::SetWVP(DirectX::FXMMATRIX WVP)
{
    pImpl->m_pEffectHelper->GetConstantBufferVariable("g_WorldViewProj")->SetFloatMatrix(4, 4, (const FLOAT*)&WVP);
}


void BasicEffect::SetDirLight(uint32_t pos, const DirectionalLight& dirLight)
{
    pImpl->m_pEffectHelper->GetConstantBufferVariable("g_DirLight")->SetRaw(&dirLight, pos * sizeof(dirLight), sizeof(dirLight));
}

void BasicEffect::SetPointLight(uint32_t pos, const PointLight& pointLight)
{
    pImpl->m_pEffectHelper->GetConstantBufferVariable("g_PointLight")->SetRaw(&pointLight, pos * sizeof(pointLight), sizeof(pointLight));
}

void BasicEffect::SetSpotLight(uint32_t pos, const SpotLight& spotLight)
{
    pImpl->m_pEffectHelper->GetConstantBufferVariable("g_SpotLight")->SetRaw(&spotLight, pos * sizeof(spotLight), sizeof(spotLight));
}

void BasicEffect::SetRenderDefault()
{
    pImpl->m_pCurrEffectPass = pImpl->m_pEffectHelper->GetEffectPass("Tessellation_BezierSurface");
    pImpl->m_pCurrInputLayout = pImpl->m_pVertexPosNormalColorLayout;
    pImpl->m_CurrTopology = D3D11_PRIMITIVE_TOPOLOGY_16_CONTROL_POINT_PATCHLIST;
}

void BasicEffect::SetTessellationFactor(float* edgeTess, float* insideTess)
{
    pImpl->m_pEffectHelper->GetConstantBufferVariable("g_QuadEdgeTess")->SetFloatVector(4, edgeTess);
    pImpl->m_pEffectHelper->GetConstantBufferVariable("g_QuadInsideTess")->SetFloatVector(2, insideTess);
}

void BasicEffect::Apply(ID3D11DeviceContext* deviceContext)
{
    XMMATRIX W = XMLoadFloat4x4(&pImpl->m_World);
    XMMATRIX WInvT = XMath::InverseTranspose(W);
    WInvT = XMMatrixTranspose(WInvT);

    pImpl->m_pEffectHelper->GetConstantBufferVariable("g_WorldInvTranspose")->SetFloatMatrix(4, 4, (FLOAT*)&WInvT);
    if (pImpl->m_pCurrEffectPass)
        pImpl->m_pCurrEffectPass->Apply(deviceContext);
}