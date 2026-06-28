#include"GameApp.h"
#include <XUtil.h>
#include <DXTrace.h>
using namespace DirectX;

GameApp::GameApp(HINSTANCE hInstance, const std::wstring& windowName, int initWidth, int initHeight)
    : D3DApp(hInstance, windowName, initWidth, initHeight),
    m_EnabledFog(true), m_EnabledOIT(true)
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

    if (!m_PostProcessEffect.InitAll(m_pd3dDevice.Get()))
        return false;

    if (!InitResource())
        return false;

    return true;
}

void GameApp::OnResize()
{
    D3DApp::OnResize();

    m_pDepthTexture = std::make_unique<Depth2D>(m_pd3dDevice.Get(), m_ClientWidth, m_ClientHeight);
    // すべてのピクセルの静的リンクリストを含むフラグメントおよびリンクバッファ  
    // そのため、バッファは十分な大きさが必要
    m_pFLStaticNodeBuffer = std::make_unique<StructuredBuffer<FLStaticNode>>(m_pd3dDevice.Get(), m_ClientWidth * m_ClientHeight * 4);
    // 初期ピクセルからのオフセットを格納するバッファ  
    // 最後のピクセル片段の初期片段に対する偏移量
    m_pStartOffsetBuffer = std::make_unique<ByteAddressBuffer>(m_pd3dDevice.Get(), m_ClientWidth * m_ClientHeight);

    m_pLitTexture = std::make_unique<Texture2D>(m_pd3dDevice.Get(),
        m_ClientWidth, m_ClientHeight, DXGI_FORMAT_R8G8B8A8_UNORM, 1,
        D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET | D3D11_BIND_UNORDERED_ACCESS);

    m_pTempTexture = std::make_unique<Texture2D>(m_pd3dDevice.Get(),
        m_ClientWidth, m_ClientHeight, DXGI_FORMAT_R8G8B8A8_UNORM, 1,
        D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET | D3D11_BIND_UNORDERED_ACCESS);

    m_pDepthTexture->SetDebugObjectName("DepthTexture");
    m_pFLStaticNodeBuffer->SetDebugObjectName("FLStaticNodeBuffer");
    m_pStartOffsetBuffer->SetDebugObjectName("StartOffsetBuffer");
    m_pLitTexture->SetDebugObjectName("LitTexture");
    m_pTempTexture->SetDebugObjectName("TempTexture");


    if (m_pCamera != nullptr)
    {
        m_pCamera->SetFrustum(XM_PI / 3, AspectRatio(), 1.0f, 1000.0f);
        m_pCamera->SetViewPort(0.0f, 0.0f, (float)m_ClientWidth, (float)m_ClientHeight);
        m_BasicEffect.SetProjMatrix(m_pCamera->GetProjMatrixXM());
    }
}

bool GameApp::InitResource()
{
    // ******************
    // GameObjects初期化
    //

    // Floor
    {
        Model* pModel = m_ModelManager.CreateFromGeometry("Ground", Geometry::CreateGrid(XMFLOAT2(160.0f, 160.0f),
            XMUINT2(50, 50), XMFLOAT2(10.0f, 10.0f),
            [](float x, float z) { return 0.3f * (z * sinf(0.1f * x) + x * cosf(0.1f * z)); },	// 高度函数
            [](float x, float z) { return XMFLOAT3{ -0.03f * z * cosf(0.1f * x) - 0.3f * cosf(0.1f * z), 1.0f,
            -0.3f * sinf(0.1f * x) + 0.03f * x * sinf(0.1f * z) }; }));

        pModel->SetDebugObjectName("Ground");
        m_TextureManager.CreateFromFile("..\\Texture\\grass.dds");
        pModel->materials[0].Set<std::string>("$Diffuse", "..\\Texture\\grass.dds");
        pModel->materials[0].Set<XMFLOAT4>("$AmbientColor", XMFLOAT4(0.2f, 0.2f, 0.2f, 1.0f));
        pModel->materials[0].Set<XMFLOAT4>("$DiffuseColor", XMFLOAT4(0.4f, 0.4f, 0.4f, 1.0f));
        pModel->materials[0].Set<XMFLOAT4>("$SpecularColor", XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f));
        pModel->materials[0].Set<float>("$SpecularPower", 16.0f);
        m_Land.SetModel(pModel);
        m_Land.GetTransform().SetPosition(0.0f, -1.0f, 0.0f);
    }

    // RedBox
    {
        Model* pModel = m_ModelManager.CreateFromGeometry("Redbox", Geometry::CreateBox(8.0f, 8.0f, 8.0f));
        pModel->SetDebugObjectName("RedBox");
        m_TextureManager.CreateFromFile("..\\Texture\\Red.dds");
        pModel->materials[0].Set<std::string>("$Diffuse", "..\\Texture\\Red.dds");
        pModel->materials[0].Set<XMFLOAT4>("$AmbientColor", XMFLOAT4(0.3f, 0.3f, 0.3f, 1.0f));
        pModel->materials[0].Set<XMFLOAT4>("$DiffuseColor", XMFLOAT4(0.6f, 0.6f, 0.6f, 1.0f));
        pModel->materials[0].Set<XMFLOAT4>("$SpecularColor", XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f));
        pModel->materials[0].Set<float>("$SpecularPower", 16.0f);
        pModel->materials[0].Set<float>("$Opacity", 0.5f);
        m_RedBox.SetModel(pModel);
        m_RedBox.GetTransform().SetPosition(-6.0f, 2.0f, -4.0f);
    }
    // YellowBox
    {
        Model* pModel = m_ModelManager.CreateFromGeometry("YellowBox", Geometry::CreateBox(8.0f, 8.0f, 8.0f));
        pModel->SetDebugObjectName("YellowBox");
        m_TextureManager.CreateFromFile("..\\Texture\\Yellow.dds");
        pModel->materials[0].Set<std::string>("$Diffuse", "..\\Texture\\Yellow.dds");
        pModel->materials[0].Set<XMFLOAT4>("$AmbientColor", XMFLOAT4(0.3f, 0.3f, 0.3f, 1.0f));
        pModel->materials[0].Set<XMFLOAT4>("$DiffuseColor", XMFLOAT4(0.6f, 0.6f, 0.6f, 1.0f));
        pModel->materials[0].Set<XMFLOAT4>("$SpecularColor", XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f));
        pModel->materials[0].Set<float>("$SpecularPower", 16.0f);
        pModel->materials[0].Set<float>("$Opacity", 0.5f);
        m_YellowBox.SetModel(pModel);
        m_YellowBox.GetTransform().SetPosition(-2.0f, 1.8f, 0.0f);
    }

    // ******************
    // Waves初期化
    //
    m_CpuWaves.InitResource(m_pd3dDevice.Get(),
        256, 256, 5.0f, 5.0f,   // 行列の頂点数およびUVの最大値
        3.0f, 0.625f,           // 時間ステップ、空間ステップ
        2.0f, 0.2f,             // 波速、粘性減衰力
        0.05f, 0.1f);           // 水流のX、Y方向の速度
    m_GpuWaves.InitResource(m_pd3dDevice.Get(),
        256, 256, 5.0f, 5.0f,
        m_TimeSetp, m_SpatialStep,
        m_WaveSpeed, m_Damping,
        m_FlowSpeedX, m_FlowSpeedY);

    // ******************
    // 乱数初期化
    //
    // 越境アクセス防止のため5から開始
    m_RandEngine.seed(std::random_device()());
    m_RowRange = std::uniform_int_distribution<UINT>(5, m_CpuWaves.RowCount() - 5);
    m_ColRange = std::uniform_int_distribution<UINT>(5, m_CpuWaves.ColumnCount() - 5);
    m_MagnitudeRange = std::uniform_real_distribution<float>(0.1f, 0.5f);

    // ******************
    // カメラ初期化
    //
    auto camera = std::make_shared<ThirdPersonCamera>();
    m_pCamera = camera;

    camera->SetViewPort(0.0f, 0.0f, (float)m_ClientWidth, (float)m_ClientHeight);
    camera->SetTarget(XMFLOAT3(0.0f, 2.5f, 0.0f));
    camera->SetDistance(20.0f);
    camera->SetDistanceMinMax(10.0f, 90.0f);
    camera->SetFrustum(XM_PI / 3, AspectRatio(), 1.0f, 1000.0f);
    camera->SetRotationX(XM_PIDIV4);

    m_BasicEffect.SetViewMatrix(camera->GetViewMatrixXM());
    m_BasicEffect.SetProjMatrix(camera->GetProjMatrixXM());

    // ******************
    // ライティング初期化
    //

    DirectionalLight dirLight[3]{};
    dirLight[0].ambient = XMFLOAT4(0.2f, 0.2f, 0.2f, 1.0f);
    dirLight[0].diffuse = XMFLOAT4(0.5f, 0.5f, 0.5f, 1.0f);
    dirLight[0].specular = XMFLOAT4(0.5f, 0.5f, 0.5f, 1.0f);
    dirLight[0].direction = XMFLOAT3(0.577f, -0.577f, 0.577f);

    dirLight[1].ambient = XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f);
    dirLight[1].diffuse = XMFLOAT4(0.2f, 0.2f, 0.2f, 1.0f);
    dirLight[1].specular = XMFLOAT4(0.25f, 0.25f, 0.25f, 1.0f);
    dirLight[1].direction = XMFLOAT3(-0.577f, -0.577f, 0.577f);

    dirLight[2].ambient = XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f);
    dirLight[2].diffuse = XMFLOAT4(0.2f, 0.2f, 0.2f, 1.0f);
    dirLight[2].specular = XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f);
    dirLight[2].direction = XMFLOAT3(0.0f, -0.707f, -0.707f);
    for (int i = 0; i < 3; ++i)
        m_BasicEffect.SetDirLight(i, dirLight[i]);

    // ******************
    // FogとBlurの初期化
    //

    m_BasicEffect.SetFogState(true);
    m_BasicEffect.SetFogColor(XMFLOAT4(0.75f, 0.75f, 0.75f, 1.0f));
    m_BasicEffect.SetFogStart(15.0f);
    m_BasicEffect.SetFogRange(135.0f);

    m_PostProcessEffect.SetBlurKernelSize(m_BlurRadius * 2 + 1);
    m_PostProcessEffect.SetBlurSigma(m_BlurSigma);

    return true;
}

void GameApp::UpdateScene(float dt)
{
    auto cam3rd = std::dynamic_pointer_cast<ThirdPersonCamera>(m_pCamera);

    ImGuiIO& io = ImGui::GetIO();
   
    if (ImGui::IsMouseDragging(ImGuiMouseButton_Right))
    {
        cam3rd->RotateX(io.MouseDelta.y * 0.01f);
        cam3rd->RotateY(io.MouseDelta.x * 0.01f);
    }
    cam3rd->Approach(-io.MouseWheel * 1.0f);

    m_BasicEffect.SetViewMatrix(m_pCamera->GetViewMatrixXM());
    m_BasicEffect.SetEyePos(m_pCamera->GetPosition());

    if (ImGui::Begin("Waves"))
    {
        ImGui::SliderFloat("TimeStep", &m_TimeSetp, 0.01f, 0.03f, "%.2f");
        ImGui::SliderFloat("SpatialStep", &m_SpatialStep, 0.5f, 1.0f, "%.3f");
        ImGui::SliderFloat("WaveSpeed", &m_WaveSpeed, 1.0f, 10.0f, "%.1f");
        ImGui::SliderFloat("Damping", &m_Damping, 0.1f, 1.0f, "%.2f");
        ImGui::SliderFloat("FlowSpeedX", &m_FlowSpeedX, 0.01f, 0.15f, "%.2f");
        ImGui::SliderFloat("FlowSpeedY", &m_FlowSpeedY, 0.01f, 0.15f, "%.2f");

        static const char* wavemode_strs[] = {
            "CPU",
            "GPU"
        };
        if (ImGui::Combo("Waves Mode", &m_WavesMode, wavemode_strs, ARRAYSIZE(wavemode_strs)))
        {
            if (m_WavesMode)
                m_GpuWaves.InitResource(m_pd3dDevice.Get(), 256, 256, 5.0f, 5.0f,
                    m_TimeSetp, m_SpatialStep,  
                    m_WaveSpeed, m_Damping,     
                    m_FlowSpeedX, m_FlowSpeedY);
            else
                m_CpuWaves.InitResource(m_pd3dDevice.Get(), 256, 256, 5.0f, 5.0f,
                    0.03f, 0.625f,
                    2.0f, 0.2f,
                    0.05f, 0.1f);

        }
        if (ImGui::Checkbox("Enable Fog", &m_EnabledFog))
        {
            m_BasicEffect.SetFogState(m_EnabledFog);
        }
        ImGui::Checkbox("Enable OIT", &m_EnabledOIT);

        
        static int mode = m_BlurMode;
        static const char* modeStrs[] = {
            "Sobel Mode",
            "Blur Mode"
        };

        if (ImGui::Combo("Mode", &mode, modeStrs, ARRAYSIZE(modeStrs)))
            m_BlurMode = mode;

        if (m_BlurMode) {
            if (ImGui::SliderInt("Blur Radius", &m_BlurRadius, 1, 15))
                m_PostProcessEffect.SetBlurKernelSize(m_BlurRadius * 2 + 1);
            if (ImGui::SliderFloat("Blur Sigma", &m_BlurSigma, 1.0f, 20.0f))
                m_PostProcessEffect.SetBlurSigma(m_BlurSigma);

            ImGui::SliderInt("Blur Times", &m_BlurTimes, 0, 5);
        }
    }
    ImGui::End();
    ImGui::Render();

    
    if (m_Timer.TotalTime() - m_BaseTime >= 0.025f)
    {
        m_BaseTime += 0.05f;
        if (m_WavesMode)
        {
            m_GpuWaves.Disturb(m_pd3dImmediateContext.Get(),
                m_RowRange(m_RandEngine), m_ColRange(m_RandEngine),
                m_MagnitudeRange(m_RandEngine));
        }
        else
        {
            m_CpuWaves.Disturb(m_RowRange(m_RandEngine), m_ColRange(m_RandEngine),
                m_MagnitudeRange(m_RandEngine));
        }

    }

    if (m_WavesMode)
        m_GpuWaves.Update(m_pd3dImmediateContext.Get(), dt);
    else
        m_CpuWaves.Update(dt);

}

void GameApp::DrawScene()
{
    // BackBufferのRTVを作成する
    if (m_FrameCount < m_BackBufferCount)
    {
        ComPtr<ID3D11Texture2D> pBackBuffer;
        m_pSwapChain->GetBuffer(0, IID_PPV_ARGS(pBackBuffer.GetAddressOf()));
        CD3D11_RENDER_TARGET_VIEW_DESC rtvDesc(D3D11_RTV_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
        m_pd3dDevice->CreateRenderTargetView(pBackBuffer.Get(), &rtvDesc, m_pRenderTargetViews[m_FrameCount].ReleaseAndGetAddressOf());
    }

    float gray[4] = { 0.75f, 0.75f, 0.75f, 1.0f };
    ID3D11RenderTargetView* pRTVs[1] = { m_EnabledOIT ? m_pTempTexture->GetRenderTarget() : m_pLitTexture->GetRenderTarget() };

    m_pd3dImmediateContext->ClearRenderTargetView(*pRTVs, gray);
    m_pd3dImmediateContext->ClearDepthStencilView(m_pDepthTexture->GetDepthStencil(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    m_pd3dImmediateContext->OMSetRenderTargets(1, pRTVs, m_pDepthTexture->GetDepthStencil());
    D3D11_VIEWPORT viewport = m_pCamera->GetViewPort();
    m_pd3dImmediateContext->RSSetViewports(1, &viewport);

    // ******************
    // 1. 不透明なオブジェクトをレンダリング
    //
    m_BasicEffect.SetRenderDefault();
    m_Land.Draw(m_pd3dImmediateContext.Get(), m_BasicEffect);

    // ******************
    // 2. 透明なオブジェクトを保存
    //
    if (m_EnabledOIT)
    {
        m_BasicEffect.ClearOITBuffers(
            m_pd3dImmediateContext.Get(),
            m_pFLStaticNodeBuffer->GetUnorderedAccess(),
            m_pStartOffsetBuffer->GetUnorderedAccess());

        m_BasicEffect.SetRenderOITStorage(
            m_pFLStaticNodeBuffer->GetUnorderedAccess(),
            m_pStartOffsetBuffer->GetUnorderedAccess(),
            m_ClientWidth);
    }
    else
    {
        m_BasicEffect.SetRenderTransparent();
    }
    m_RedBox.Draw(m_pd3dImmediateContext.Get(), m_BasicEffect);
    m_YellowBox.Draw(m_pd3dImmediateContext.Get(), m_BasicEffect);

    if (m_WavesMode)
        m_GpuWaves.Draw(m_pd3dImmediateContext.Get(), m_BasicEffect);
    else
        m_CpuWaves.Draw(m_pd3dImmediateContext.Get(), m_BasicEffect);

    // Clera
    m_pd3dImmediateContext->OMSetRenderTargets(0, nullptr, nullptr);

    // ******************
    // 3. RenderOIT
    //
    if (m_EnabledOIT)
    {
        m_BasicEffect.RenderOIT(
            m_pd3dImmediateContext.Get(),
            m_pFLStaticNodeBuffer->GetShaderResource(),
            m_pStartOffsetBuffer->GetShaderResource(),
            m_pTempTexture->GetShaderResource(),
            m_pLitTexture->GetRenderTarget(),
            m_pCamera->GetViewPort()
        );
    }

    // ******************
    // 4. Filtering
    //

    if (m_BlurMode == 1)
    {
        for (int i = 0; i < m_BlurTimes; ++i)
        {
            m_PostProcessEffect.ComputeGaussianBlurX(m_pd3dImmediateContext.Get(),
                m_pLitTexture->GetShaderResource(),
                m_pTempTexture->GetUnorderedAccess(),
                m_ClientWidth, m_ClientHeight);
            m_PostProcessEffect.ComputeGaussianBlurY(m_pd3dImmediateContext.Get(),
                m_pTempTexture->GetShaderResource(),
                m_pLitTexture->GetUnorderedAccess(),
                m_ClientWidth, m_ClientHeight);
        }

        // RGB->sRGB
        m_PostProcessEffect.RenderComposite(m_pd3dImmediateContext.Get(),
            m_pLitTexture->GetShaderResource(),
            nullptr,
            GetBackBufferRTV(),
            m_pCamera->GetViewPort());
    }
    // Sobel Filter
    else
    {
        m_PostProcessEffect.ComputeSobel(m_pd3dImmediateContext.Get(),
            m_pLitTexture->GetShaderResource(),
            m_pTempTexture->GetUnorderedAccess(),
            m_ClientWidth, m_ClientHeight);

        m_PostProcessEffect.RenderComposite(m_pd3dImmediateContext.Get(),
            m_pLitTexture->GetShaderResource(),
            m_pTempTexture->GetShaderResource(),
            GetBackBufferRTV(),
            m_pCamera->GetViewPort()
        );
    }

    pRTVs[0] = GetBackBufferRTV();
    m_pd3dImmediateContext->OMSetRenderTargets(1, pRTVs, nullptr);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    HR(m_pSwapChain->Present(0, m_IsDxgiFlipModel ? DXGI_PRESENT_ALLOW_TEARING : 0));

}