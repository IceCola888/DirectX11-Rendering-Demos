#include "GameApp.h"
#include <XUtil.h>
#include <DXTrace.h>
using namespace DirectX;

#pragma warning(disable: 26812)

GameApp::GameApp(HINSTANCE hInstance, const std::wstring& windowName, int initWidth, int initHeight)
    : D3DApp(hInstance, windowName, initWidth, initHeight)
{
}

GameApp::~GameApp()
{
}

bool GameApp::Init()
{
    if (!D3DApp::Init())
        return false;

    m_TextureManager.Init(m_pd3dDevice.Get());
    m_ModelManager.Init(m_pd3dDevice.Get());

    // 以下のエフェクトで使用するため、すべてのレンダリングステートを必ず先に初期化すること
    RenderStates::InitAll(m_pd3dDevice.Get());

    if (!m_BasicEffect.InitAll(m_pd3dDevice.Get()))
        return false;

    if (!m_SkyboxEffect.InitAll(m_pd3dDevice.Get()))
        return false;

    if (!m_FireEffect.InitAll(m_pd3dDevice.Get(), L"Shaders\\Fire.hlsl"))
        return false;

    if (!m_RainEffect.InitAll(m_pd3dDevice.Get(), L"Shaders\\Rain.hlsl"))
        return false;

    if (!m_InsFire.InitAll(m_pd3dDevice.Get()))
        return false;

    if (!m_InsFire1.InitAll(m_pd3dDevice.Get()))
        return false;

    if (!InitResource())
        return false;

    return true;
}

void GameApp::OnResize()
{
    D3DApp::OnResize();

    m_pDepthTexture = std::make_unique<Depth2D>(m_pd3dDevice.Get(), m_ClientWidth, m_ClientHeight);
    m_pLitTexture = std::make_unique<Texture2D>(m_pd3dDevice.Get(), m_ClientWidth, m_ClientHeight, DXGI_FORMAT_R8G8B8A8_UNORM);

    m_pDepthTexture->SetDebugObjectName("DepthTexture");
    m_pLitTexture->SetDebugObjectName("LitTexture");

    if (m_pCamera != nullptr)
    {
        m_pCamera->SetFrustum(XM_PI / 3, AspectRatio(), 1.0f, 1000.0f);
        m_pCamera->SetViewPort(0.0f, 0.0f, (float)m_ClientWidth, (float)m_ClientHeight);
        m_BasicEffect.SetProjMatrix(m_pCamera->GetProjMatrixXM());
        m_SkyboxEffect.SetProjMatrix(m_pCamera->GetProjMatrixXM());
        m_FireEffect.SetProjMatrix(m_pCamera->GetProjMatrixXM());
        m_RainEffect.SetProjMatrix(m_pCamera->GetProjMatrixXM());
    }
}

bool GameApp::InitResource()
{
    InitParticleBuffer();
    InitParticleFire1();

    // ******************
    // カメラ初期化
    //

    auto camera = std::make_shared<FirstPersonCamera>();
    m_pCamera = camera;

    camera->SetViewPort(0.0f, 0.0f, (float)m_ClientWidth, (float)m_ClientHeight);
    camera->SetFrustum(XM_PI / 3, AspectRatio(), 1.0f, 1000.0f);
    camera->LookTo(XMFLOAT3(0.0f, 0.0f, -10.0f), XMFLOAT3(0.0f, 0.0f, 1.0f), XMFLOAT3(0.0f, 1.0f, 0.0f));

    // ******************
    // 初始化特效
    //

    m_BasicEffect.SetViewMatrix(camera->GetViewMatrixXM());
    m_BasicEffect.SetProjMatrix(camera->GetProjMatrixXM());
    m_BasicEffect.SetFogState(false);

    m_FireEffect.SetBlendState(RenderStates::BSAlphaWeightedAdditive.Get(), nullptr, 0xFFFFFFFF);
    m_FireEffect.SetDepthStencilState(RenderStates::DSSNoDepthWrite.Get(), 0);
    m_FireEffect.SetViewMatrix(camera->GetViewMatrixXM());
    m_FireEffect.SetProjMatrix(camera->GetProjMatrixXM());

    m_RainEffect.SetDepthStencilState(RenderStates::DSSNoDepthWrite.Get(), 0);
    m_RainEffect.SetViewMatrix(camera->GetViewMatrixXM());
    m_RainEffect.SetProjMatrix(camera->GetProjMatrixXM());

    m_SkyboxEffect.SetViewMatrix(camera->GetViewMatrixXM());
    m_SkyboxEffect.SetProjMatrix(camera->GetProjMatrixXM());

    // ******************
    // ゲームオブジェクト初期化
    //

    CreateRandomTrees();

    // 地面初期化
    Model* pModel = m_ModelManager.CreateFromFile("..\\Model\\ground_35.obj");
    pModel->SetDebugObjectName("Ground");
    m_Ground.SetModel(pModel);

    // Skybox
    {
        Model* pModel = m_ModelManager.CreateFromGeometry("Skybox", Geometry::CreateBox());
        pModel->SetDebugObjectName("Skybox");
        m_Skybox.SetModel(pModel);
        m_TextureManager.CreateFromFile("..\\Texture\\grasscube1024.dds", false);
        pModel->materials[0].Set<std::string>("$Skybox", "..\\Texture\\grasscube1024.dds");
    }

    // ******************
    // Particle System
    //
    m_TextureManager.CreateFromFile("..\\Texture\\flare0.dds", false);
    m_TextureManager.CreateFromFile("..\\Texture\\raindrop.dds", false);

    std::mt19937 randEngine;
    randEngine.seed(std::random_device()());
    std::uniform_real_distribution<float> randF(-1.0f, 1.0f);
    std::vector<float> randomValues(4096);

    CD3D11_TEXTURE1D_DESC texDesc(DXGI_FORMAT_R32G32B32A32_FLOAT, 1024, 1, 1);
    D3D11_SUBRESOURCE_DATA initData{ randomValues.data(), 1024 * GetFormatSize(DXGI_FORMAT_R32G32B32A32_FLOAT) };
    ComPtr<ID3D11Texture1D> pRandomTex;
    ComPtr<ID3D11ShaderResourceView> pRandomTexSRV;

    std::generate(randomValues.begin(), randomValues.end(), [&]() { return randF(randEngine); });
    HR(m_pd3dDevice->CreateTexture1D(&texDesc, &initData, pRandomTex.ReleaseAndGetAddressOf()));
    HR(m_pd3dDevice->CreateShaderResourceView(pRandomTex.Get(), nullptr, pRandomTexSRV.ReleaseAndGetAddressOf()));
    m_TextureManager.AddTexture("FireRandomTex", pRandomTexSRV.Get());

    m_Fire.InitResource(m_pd3dDevice.Get(), 500);
    m_Fire.SetTextureInput(m_TextureManager.GetTexture("..\\Texture\\flare0.dds"));
    m_Fire.SetTextureRandom(m_TextureManager.GetTexture("FireRandomTex"));
    m_Fire.SetEmitPos(XMFLOAT3(0.0f, -1.0f, 0.0f));
    m_Fire.SetEmitDir(XMFLOAT3(0.0f, 1.0f, 0.0f));
    m_Fire.SetAcceleration(XMFLOAT3(0.0f, 7.8f, 0.0f));
    m_Fire.SetEmitInterval(0.005f);
    m_Fire.SetAliveTime(1.0f);
    m_Fire.SetDebugObjectName("Fire");


    std::generate(randomValues.begin(), randomValues.end(), [&]() { return randF(randEngine); });
    HR(m_pd3dDevice->CreateTexture1D(&texDesc, &initData, pRandomTex.ReleaseAndGetAddressOf()));
    HR(m_pd3dDevice->CreateShaderResourceView(pRandomTex.Get(), nullptr, pRandomTexSRV.ReleaseAndGetAddressOf()));
    m_TextureManager.AddTexture("RainRandomTex", pRandomTexSRV.Get());

    m_Rain.InitResource(m_pd3dDevice.Get(), 10000);
    m_Rain.SetTextureInput(m_TextureManager.GetTexture("..\\Texture\\raindrop.dds"));
    m_Rain.SetTextureRandom(m_TextureManager.GetTexture("RainRandomTex"));
    m_Rain.SetEmitDir(XMFLOAT3(0.0f, -1.0f, 0.0f));
    m_Rain.SetAcceleration(XMFLOAT3(-1.0f, -9.8f, 0.0f));
    m_Rain.SetEmitInterval(0.0015f);
    m_Rain.SetAliveTime(3.0f);
    m_Rain.SetDebugObjectName("Rain");


    // ******************
    // ライティング初期化
    //

    DirectionalLight dirLight[4];
    dirLight[0].ambient = XMFLOAT4(0.15f, 0.15f, 0.15f, 1.0f);
    dirLight[0].diffuse = XMFLOAT4(0.25f, 0.25f, 0.25f, 1.0f);
    dirLight[0].specular = XMFLOAT4(0.1f, 0.1f, 0.1f, 1.0f);
    dirLight[0].direction = XMFLOAT3(-0.577f, -0.577f, 0.577f);
    dirLight[1] = dirLight[0];
    dirLight[1].direction = XMFLOAT3(0.577f, -0.577f, 0.577f);
    dirLight[2] = dirLight[0];
    dirLight[2].direction = XMFLOAT3(0.577f, -0.577f, -0.577f);
    dirLight[3] = dirLight[0];
    dirLight[3].direction = XMFLOAT3(-0.577f, -0.577f, -0.577f);
    for (int i = 0; i < 4; ++i)
        m_BasicEffect.SetDirLight(i, dirLight[i]);

    m_TextureManager.CreateFromFile("..\\Texture\\fire_01.png", false);
    m_InsFire.SetParticleTexture(m_TextureManager.GetTexture("..\\Texture\\fire_01.png"));
    m_TextureManager.CreateFromFile("..\\Texture\\star_05.png", false);
    m_InsFire1.SetParticleTexture(m_TextureManager.GetTexture("..\\Texture\\star_05.png"));


    return true;

}

void GameApp::CreateRandomTrees()
{
    Model* pModel = m_ModelManager.CreateFromFile("..\\Model\\tree.obj");
    pModel->SetDebugObjectName("Trees");
    m_Trees.SetModel(pModel);
    XMMATRIX S = XMMatrixScaling(0.015f, 0.015f, 0.015f);

    BoundingBox treeBox = m_Trees.GetModel()->boundingbox;

    treeBox.Transform(treeBox, S);
    float Ty = -(treeBox.Center.y - treeBox.Extents.y + 2.0f);
    // ランダムの木を設定
    std::vector<BasicEffect::InstancedData> treeData(144);
    m_pInstancedBuffer = std::make_unique<Buffer>(m_pd3dDevice.Get(),
        CD3D11_BUFFER_DESC(sizeof(BasicEffect::InstancedData) * 144, D3D11_BIND_VERTEX_BUFFER,
            D3D11_USAGE_DYNAMIC, D3D11_CPU_ACCESS_WRITE));
    m_pInstancedBuffer->SetDebugObjectName("InstancedBuffer");

    std::mt19937 rng;
    rng.seed(std::random_device()());
    std::uniform_real_distribution<float> radiusNormDist(0.0f, 30.0f);
    std::uniform_real_distribution<float> normDist;
    float theta = 0.0f;
    int pos = 0;
    Transform transform;
    transform.SetScale(0.015f, 0.015f, 0.015f);
    for (int i = 0; i < 16; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            for (int k = 0; k < 2 * j + 1; ++k, ++pos)
            {
                float radius = (float)(radiusNormDist(rng) + 30 * j + 5);
                float randomRad = normDist(rng) * XM_2PI / 16;
                transform.SetRotation(0.0f, normDist(rng) * XM_2PI, 0.0f);
                transform.SetPosition(radius * cosf(theta + randomRad), Ty, radius * sinf(theta + randomRad));

                XMStoreFloat4x4(&treeData[pos].world,
                    XMMatrixTranspose(transform.GetLocalToWorldMatrixXM()));
                XMStoreFloat4x4(&treeData[pos].worldInvTranspose,
                    XMMatrixTranspose(XMath::InverseTranspose(transform.GetLocalToWorldMatrixXM())));
            }
        }
        theta += XM_2PI / 16;
    }

    memcpy_s(m_pInstancedBuffer->MapDiscard(m_pd3dImmediateContext.Get()), m_pInstancedBuffer->GetByteWidth(),
        treeData.data(), treeData.size() * sizeof(BasicEffect::InstancedData));
    m_pInstancedBuffer->Unmap(m_pd3dImmediateContext.Get());
}

void GameApp::InitParticleBuffer()
{
    // ParticlePool

    std::vector<Particle> particles(m_DeadListCount);
    std::fill(particles.begin(), particles.end(), Particle{ XMFLOAT3(0.0f, 0.0f, 0.0f),0.0f, XMFLOAT3(0.0f, 1.0f, 0.0f), 1 });

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = particles.data();
    initData.SysMemPitch = 0;
    initData.SysMemSlicePitch = 0;

    m_pParticlePool = std::make_unique<StructuredBuffer<Particle>>(m_pd3dDevice.Get(), m_maxParticles);
    m_pDeadlistMain = std::make_unique<AppendConsumeBuffer<Particle>>(m_pd3dDevice.Get(), &initData, m_DeadListCount);
    m_pCurrParticleBuffer = std::make_unique<AppendConsumeBuffer<Particle>>(m_pd3dDevice.Get(), &initData, m_DeadListCount);
    m_pNewParticleBuffer = std::make_unique<AppendConsumeBuffer<Particle>>(m_pd3dDevice.Get(), &initData, m_DeadListCount);

    m_pCurrParticleBuffer->SetDebugObjectName("CurrParticleBuffer");
    m_pNewParticleBuffer->SetDebugObjectName("NewParticleBuffer");
    m_pDeadlistMain->SetDebugObjectName("DeadList");
    m_pParticlePool->SetDebugObjectName("ParticlePool");

    // ConstantBuffer
    CD3D11_BUFFER_DESC bufferDesc(
        sizeof(numParticles), D3D11_BIND_CONSTANT_BUFFER, D3D11_USAGE_DEFAULT);

    numParticles cInit = {};
    cInit.g_numParticles = 0;
    cInit.g_pad = 0;
    cInit.g_pad1 = 0;
    cInit.g_pad2 = 0;

    initData.pSysMem = &cInit;
    m_pParticleCBuffer = std::make_unique<Buffer>(m_pd3dDevice.Get(), bufferDesc);
    m_pParticleCBuffer->SetDebugObjectName("ParticleCBuffer");


    // IndirectArgumentBuffer
    m_pRenderBuffer = std::make_unique<Buffer>(m_pd3dDevice.Get(), nullptr,
        CD3D11_BUFFER_DESC(4 * sizeof(UINT), 0, D3D11_USAGE_DEFAULT, 0, D3D11_RESOURCE_MISC_DRAWINDIRECT_ARGS, 0));
    m_pRenderBuffer->SetDebugObjectName("ParticleRenderBuffer");
}

void GameApp::InitParticleFire1()
{
    // ParticlePool

    std::vector<Particle> particles(m_DeadListCount);
    std::fill(particles.begin(), particles.end(), Particle{ XMFLOAT3(0.0f, 0.0f, 0.0f),0.0f, XMFLOAT3(0.0f, 1.0f, 0.0f), 1 });

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = particles.data();
    initData.SysMemPitch = 0;
    initData.SysMemSlicePitch = 0;

    m_pDeadlistMain1 = std::make_unique<AppendConsumeBuffer<Particle>>(m_pd3dDevice.Get(), &initData, m_DeadListCount);
    m_pCurrParticleBuffer1 = std::make_unique<AppendConsumeBuffer<Particle>>(m_pd3dDevice.Get(), &initData, m_DeadListCount);
    m_pNewParticleBuffer1 = std::make_unique<AppendConsumeBuffer<Particle>>(m_pd3dDevice.Get(), &initData, m_DeadListCount);

    m_pCurrParticleBuffer1->SetDebugObjectName("CurrParticleBuffer1");
    m_pNewParticleBuffer1->SetDebugObjectName("NewParticleBuffer1");
    m_pDeadlistMain1->SetDebugObjectName("DeadList1");


    // ConstantBuffer
    CD3D11_BUFFER_DESC bufferDesc(
        sizeof(numParticles), D3D11_BIND_CONSTANT_BUFFER, D3D11_USAGE_DEFAULT);

    numParticles cInit = {};
    cInit.g_numParticles = 0;
    cInit.g_pad = 0;
    cInit.g_pad1 = 0;
    cInit.g_pad2 = 0;

    initData.pSysMem = &cInit;
    m_pParticleCBuffer1 = std::make_unique<Buffer>(m_pd3dDevice.Get(), bufferDesc);
    m_pParticleCBuffer1->SetDebugObjectName("ParticleCBuffer1");

    // IndirectArgumentBuffer
    m_pRenderBuffer1 = std::make_unique<Buffer>(m_pd3dDevice.Get(), nullptr,
        CD3D11_BUFFER_DESC(4 * sizeof(UINT), 0, D3D11_USAGE_DEFAULT, 0, D3D11_RESOURCE_MISC_DRAWINDIRECT_ARGS, 0));
    m_pRenderBuffer1->SetDebugObjectName("ParticleRenderBuffer1");
}

void GameApp::UpdateScene(float dt)
{
    auto cam1st = std::dynamic_pointer_cast<FirstPersonCamera>(m_pCamera);

    ImGuiIO& io = ImGui::GetIO();
    // ******************
    // FirstPerson Camera
    //
    float d1 = 0.0f, d2 = 0.0f;
    if (ImGui::IsKeyDown(ImGuiKey_W))
        d1 += dt;
    if (ImGui::IsKeyDown(ImGuiKey_S))
        d1 -= dt;
    if (ImGui::IsKeyDown(ImGuiKey_A))
        d2 -= dt;
    if (ImGui::IsKeyDown(ImGuiKey_D))
        d2 += dt;

    cam1st->Walk(d1 * 6.0f);
    cam1st->Strafe(d2 * 6.0f);

    if (ImGui::IsMouseDragging(ImGuiMouseButton_Right))
    {
        cam1st->Pitch(io.MouseDelta.y * 0.01f);
        cam1st->RotateY(io.MouseDelta.x * 0.01f);
    }

    if (ImGui::Begin("Particle System"))
    {
        
        if (ImGui::SliderFloat("EmitterPosX", &m_EmitterPos.x, -10.0f, 10.0f, "%.1f")) {}
        if (ImGui::SliderFloat("EmitterPosY", &m_EmitterPos.y, 0.0f, 10.0f, "%.1f")) {}
        if (ImGui::SliderFloat("EmitterPosZ", &m_EmitterPos.z, -10.0f, 10.0f, "%.1f")) {}

        if (ImGui::SliderFloat("ConsumerPosX", &m_ConsumerPos.x, -10.0f, 10.0f, "%.1f")) {}
        if (ImGui::SliderFloat("ConsumerPosY", &m_ConsumerPos.y, -10.0f, 10.0f, "%.1f")) {}
        if (ImGui::SliderFloat("ConsumerPosZ", &m_ConsumerPos.z, -10.0f, 10.0f, "%.1f")) {}
    }
    ImGui::End();
    ImGui::Render();

    // 位置を [-80.0f, 80.0f] の範囲に制限  
    // 地面を突き抜けないようにする
    XMFLOAT3 adjustedPos;
    XMStoreFloat3(&adjustedPos, XMVectorClamp(cam1st->GetPositionXM(), XMVectorReplicate(-80.0f), XMVectorReplicate(80.0f)));
    cam1st->SetPosition(adjustedPos);

    m_SkyboxEffect.SetViewMatrix(m_pCamera->GetViewMatrixXM());
    m_BasicEffect.SetViewMatrix(m_pCamera->GetViewMatrixXM());
    m_BasicEffect.SetEyePos(m_pCamera->GetPosition());


    // ******************
    // Particle System
    //
    if (m_isFirstTime)
    {
        m_InsFire.InitParticle(m_pd3dImmediateContext.Get(),
            m_pCurrParticleBuffer->GetUnorderedAccess(), m_pNewParticleBuffer->GetUnorderedAccess(), m_pDeadlistMain->GetUnorderedAccess(),
            m_DeadListCount);
        m_InsFire1.InitParticle(m_pd3dImmediateContext.Get(),
            m_pCurrParticleBuffer1->GetUnorderedAccess(), m_pNewParticleBuffer1->GetUnorderedAccess(), m_pDeadlistMain1->GetUnorderedAccess(),
            m_DeadListCount);
        m_isFirstTime = false;

    }

    XMFLOAT3 cameraPos = m_pCamera->GetPosition();

    m_InsFire.SetConsumerPosition(m_ConsumerPos);
    m_InsFire.SetEmitterPosition(m_EmitterPos);

    m_InsFire1.SetConsumerPosition(m_ConsumerPos);
    m_InsFire1.SetEmitterPosition(XMFLOAT4(m_EmitterPos.x + 0.5f, m_EmitterPos.y, m_EmitterPos.z, m_EmitterPos.w));

    m_deltaTime += dt * 15.0f;
    m_deltaTime1 += dt * 15.0f;

    m_InsFire.SetTimeFactor(dt * 0.5f);
    m_InsFire1.SetTimeFactor(dt * 0.5f);

    if (m_deltaTime > 1.5f) {
        m_InsFire.InjectParticle(m_pd3dImmediateContext.Get(), m_pCurrParticleBuffer->GetUnorderedAccess(), m_pDeadlistMain->GetUnorderedAccess());
        m_deltaTime -= 1.5f;
    }
    if (m_deltaTime1 > 1.5f)
    {
        m_InsFire1.InjectParticle(m_pd3dImmediateContext.Get(), m_pCurrParticleBuffer1->GetUnorderedAccess(), m_pDeadlistMain1->GetUnorderedAccess());
        m_deltaTime1 -= 1.5f;
    }

    m_InsFire.UpdateParticle(m_pd3dImmediateContext.Get(),
        m_pParticleCBuffer->GetBuffer(), m_pRenderBuffer->GetBuffer(),
        m_pCurrParticleBuffer->GetUnorderedAccess(), m_pNewParticleBuffer->GetUnorderedAccess(), m_pDeadlistMain->GetUnorderedAccess(), m_maxParticles);

    m_InsFire1.UpdateParticle(m_pd3dImmediateContext.Get(),
        m_pParticleCBuffer1->GetBuffer(), m_pRenderBuffer1->GetBuffer(),
        m_pCurrParticleBuffer1->GetUnorderedAccess(), m_pNewParticleBuffer1->GetUnorderedAccess(), m_pDeadlistMain1->GetUnorderedAccess(), m_maxParticles);


    m_InsFire.SetViewMatrix(m_pCamera->GetViewMatrixXM());
    m_InsFire.SetProjMatrix(m_pCamera->GetProjMatrixXM());
    m_InsFire.SetTransformMatrix();

    m_InsFire1.SetViewMatrix(m_pCamera->GetViewMatrixXM());
    m_InsFire1.SetProjMatrix(m_pCamera->GetProjMatrixXM());
    m_InsFire1.SetTransformMatrix();

}

void GameApp::DrawScene()
{
    if (m_FrameCount < m_BackBufferCount)
    {
        ComPtr<ID3D11Texture2D> pBackBuffer;
        m_pSwapChain->GetBuffer(0, IID_PPV_ARGS(pBackBuffer.GetAddressOf()));
        CD3D11_RENDER_TARGET_VIEW_DESC rtvDesc(D3D11_RTV_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
        m_pd3dDevice->CreateRenderTargetView(pBackBuffer.Get(), &rtvDesc, m_pRenderTargetViews[m_FrameCount].ReleaseAndGetAddressOf());
    }

    float black[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    m_pd3dImmediateContext->ClearRenderTargetView(m_pLitTexture->GetRenderTarget(), black);
    m_pd3dImmediateContext->ClearDepthStencilView(m_pDepthTexture->GetDepthStencil(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    ID3D11RenderTargetView* pRTVs[]{ m_pLitTexture->GetRenderTarget() };
    m_pd3dImmediateContext->OMSetRenderTargets(1, pRTVs, m_pDepthTexture->GetDepthStencil());
    D3D11_VIEWPORT vp = m_pCamera->GetViewPort();
    m_pd3dImmediateContext->RSSetViewports(1, &vp);

    m_BasicEffect.DrawInstanced(m_pd3dImmediateContext.Get(), *m_pInstancedBuffer, m_Trees, 144);
    // Render Floor
    m_BasicEffect.SetRenderDefault();
    m_Ground.Draw(m_pd3dImmediateContext.Get(), m_BasicEffect);

    pRTVs[0] = GetBackBufferRTV();
    m_pd3dImmediateContext->RSSetViewports(1, &vp);
    m_pd3dImmediateContext->OMSetRenderTargets(1, pRTVs, nullptr);
    m_SkyboxEffect.SetRenderDefault();
    m_SkyboxEffect.SetDepthTexture(m_pDepthTexture->GetShaderResource());
    m_SkyboxEffect.SetLitTexture(m_pLitTexture->GetShaderResource());
    m_Skybox.Draw(m_pd3dImmediateContext.Get(), m_SkyboxEffect);
    m_SkyboxEffect.SetDepthTexture(nullptr);
    m_SkyboxEffect.SetLitTexture(nullptr);
    m_SkyboxEffect.Apply(m_pd3dImmediateContext.Get());

    m_pd3dImmediateContext->OMSetRenderTargets(1, pRTVs, m_pDepthTexture->GetDepthStencil());
    m_InsFire.RenderParticle(m_pd3dImmediateContext.Get(), m_pRenderBuffer->GetBuffer(), m_pNewParticleBuffer->GetShaderResource());
    m_InsFire1.RenderParticle(m_pd3dImmediateContext.Get(), m_pRenderBuffer1->GetBuffer(), m_pNewParticleBuffer1->GetShaderResource());

    m_pCurrParticleBuffer.swap(m_pNewParticleBuffer);
    m_pCurrParticleBuffer1.swap(m_pNewParticleBuffer1);


    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    HR(m_pSwapChain->Present(0, m_IsDxgiFlipModel ? DXGI_PRESENT_ALLOW_TEARING : 0));

}