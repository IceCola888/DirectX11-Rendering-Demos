#include"Waves.h"
#include<DXTrace.h>
#include <ModelManager.h>
#include <TextureManager.h>

#pragma warning(disable: 26812)

using namespace DirectX;
using namespace Microsoft::WRL;

uint32_t Waves::RowCount() const
{
	return m_NumRows;
}

uint32_t Waves::ColumnCount() const
{
	return m_NumCols;
}

void Waves::InitResource(ID3D11Device* device, uint32_t rows, uint32_t cols,
	float texU, float texV, float timeStep, float spatialStep,
	float waveSpeed, float damping, float flowSpeedX, float flowSpeedY, bool cpuWrite)
{
    m_NumRows = rows;
    m_NumCols = cols;

    m_TexU = texU;
    m_TexV = texV;

    m_TimeStep = timeStep;          // 時間ステップ t
    m_SpatialStep = spatialStep;    // 空間ステップ d

    m_FlowSpeedX = flowSpeedX;      // X方向のテクスチャオフセット
    m_FlowSpeedY = flowSpeedY;      // Y方向のテクスチャオフセット
    
    m_AccumulateTime = 0.0f;        // 波の更新に使うタイマー

    // 減衰係数 u × 時間ステップ t + 2
    float d = damping * timeStep + 2.0f;
    // 波動方程式の係数：c² × t² / d²
    float e = (waveSpeed * waveSpeed) * (timeStep * timeStep) / (spatialStep * spatialStep);

    m_K1 = (damping * timeStep - 2.0f) / d; // 一つ前の時刻の係数 
    m_K2 = (4.0f - 8.0f * e) / d;           // 現在の時刻の係数  
    m_K3 = (2.0f * e) / d;                  // 空間的変位に対する係数

    m_MeshData = Geometry::CreateGrid(XMFLOAT2((cols - 1) * spatialStep, (rows - 1) * spatialStep), XMUINT2(cols - 1, rows - 1), XMFLOAT2(1.0f, 1.0f));
    Model::CreateFromGeometry(m_Model, device, m_MeshData, cpuWrite);
    m_pModel = &m_Model;
    

    if (TextureManager::Get().GetTexture("..\\Texture\\water2.dds") == nullptr)
        TextureManager::Get().CreateFromFile("..\\Texture\\water2.dds");

    m_Model.materials[0].Set<std::string>("$Diffuse", "..\\Texture\\water2.dds");
    m_Model.materials[0].Set<XMFLOAT4>("$AmbientColor", XMFLOAT4(0.2f, 0.2f, 0.2f, 1.0f));
    m_Model.materials[0].Set<XMFLOAT4>("$DiffuseColor", XMFLOAT4(0.6f, 0.6f, 0.6f, 1.0f));
    m_Model.materials[0].Set<XMFLOAT4>("$SpecularColor", XMFLOAT4(0.4f, 0.4f, 0.4f, 1.0f));
    m_Model.materials[0].Set<float>("$Opacity", 0.5f);// Alpha
    m_Model.materials[0].Set<float>("$SpecularPower", 32.0f);
    m_Model.materials[0].Set<XMFLOAT2>("$TexOffset", XMFLOAT2());
    m_Model.materials[0].Set<XMFLOAT2>("$TexScale", XMFLOAT2(m_TexU, m_TexV));
}


void CpuWaves::InitResource(ID3D11Device* device,
    uint32_t rows, uint32_t cols, float texU, float texV, float timeStep, float spatialStep,
    float waveSpeed, float damping, float flowSpeedX, float flowSpeedY)
{
    Waves::InitResource(device, rows, cols, texU, texV, 
        timeStep,spatialStep, 
        waveSpeed, damping, 
        flowSpeedX, flowSpeedY, 
        true);

    // 頂点データを取得
    m_CurrSolution.swap(m_MeshData.vertices);
    // 頂点数に合わせて維持
    m_PrevSolution.resize(m_CurrSolution.size());
    m_CurrNormals.resize(m_CurrSolution.size());
    // 頂点位置をPrevにコピー
    std::copy(m_CurrSolution.begin(), m_CurrSolution.end(), m_PrevSolution.begin());
}

void CpuWaves::Update(float dt)
{
    m_AccumulateTime += dt;

    // テクスチャのオフセットを更新
    auto& texOffset = m_Model.materials[0].Get<XMFLOAT2>("$TexOffset");
    texOffset.x += m_FlowSpeedX * dt;
    texOffset.y += m_FlowSpeedY * dt;

    // 累積時間が時間ステップを超えたときのみ更新
    if (m_AccumulateTime > m_TimeStep / 3)
    {
        m_isUpdated = true;
        // 内部の頂点のみ更新する
        for (size_t i = 1; i < m_NumRows - 1; ++i)
        {
            for (size_t j = 1; j < m_NumCols - 1; ++j)
            {
                // 更新後に前回のデータは不要になるため、結果を Prev[i][j] に保存  
                // Prev[i][j] は Next[i][j] の計算時にしか使われないため、上書きが可能
                m_PrevSolution[i * m_NumCols + j].y =
                    m_K1 * m_PrevSolution[i * m_NumCols + j].y +
                    m_K2 * m_CurrSolution[i * m_NumCols + j].y +
                    m_K3 * (m_CurrSolution[(i + 1) * m_NumCols + j].y +
                        m_CurrSolution[(i - 1) * m_NumCols + j].y +
                        m_CurrSolution[i * m_NumCols + j + 1].y +
                        m_CurrSolution[i * m_NumCols + j - 1].y);
            }
        }

        // 結果を前回バッファに書いたため
        // 次回用と現在のバッファをスワップする
        m_PrevSolution.swap(m_CurrSolution);

        m_AccumulateTime = 0.0f;    // Time Reset

        // 有限差分法で法線ベクトルを計算
        for (size_t i = 1; i < m_NumRows - 1; ++i)
        {
            for (size_t j = 1; j < m_NumCols - 1; ++j)
            {
                float left = m_CurrSolution[i * m_NumCols + j - 1].y;
                float right = m_CurrSolution[i * m_NumCols + j + 1].y;
                float top = m_CurrSolution[(i - 1) * m_NumCols + j].y;
                float bottom = m_CurrSolution[(i + 1) * m_NumCols + j].y;
                m_CurrNormals[i * m_NumCols + j] = XMFLOAT3(-right + left, 2.0f * m_SpatialStep, bottom - top);
                XMVECTOR nVec = XMVector3Normalize(XMLoadFloat3(&m_CurrNormals[i * m_NumCols + j]));
                XMStoreFloat3(&m_CurrNormals[i * m_NumCols + j], nVec);
            }
        }
    }
}


void CpuWaves::Disturb(uint32_t i, uint32_t j, float magnitude)
{
    // 境界では波を発生させない
    assert(i > 1 && i < m_NumRows - 2);
    assert(j > 1 && j < m_NumCols - 2);

    float halfMag = 0.5f * magnitude;

    // ある頂点に外部からの擾乱（高さの変化）を加えると、  
    // その擾乱は隣接する頂点にも伝播するが、影響は元の半分となる

    // 頂点[i][j]とその隣接頂点の高さを変更
    size_t curr = i * (size_t)m_NumCols + j;

    m_CurrSolution[curr].y += magnitude;

    m_CurrSolution[curr - 1].y += halfMag;
    m_CurrSolution[curr + 1].y += halfMag;
    m_CurrSolution[curr - m_NumCols].y += halfMag;
    m_CurrSolution[curr + m_NumCols].y += halfMag;

    m_CurrSolution[curr - m_NumCols - 1].y += halfMag;
    m_CurrSolution[curr - m_NumCols + 1].y += halfMag;
    m_CurrSolution[curr + m_NumCols - 1].y += halfMag;
    m_CurrSolution[curr + m_NumCols + 1].y += halfMag;

    m_isUpdated = true;
}

void CpuWaves::Draw(ID3D11DeviceContext* deviceContext, IEffect& effect)
{
    // 動的頂点バッファのデータを更新
    if (m_isUpdated)
    {
        m_isUpdated = false;
        
        D3D11_MAPPED_SUBRESOURCE mappedData;
        deviceContext->Map(m_Model.meshdatas[0].m_pVertices.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedData);
        memcpy_s(mappedData.pData, m_Model.meshdatas[0].m_VertexCount * sizeof(XMFLOAT3),
            m_CurrSolution.data(), (uint32_t)m_CurrSolution.size() * sizeof(XMFLOAT3));
        deviceContext->Unmap(m_Model.meshdatas[0].m_pVertices.Get(), 0);

        deviceContext->Map(m_Model.meshdatas[0].m_pNormals.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedData);
        memcpy_s(mappedData.pData, m_Model.meshdatas[0].m_VertexCount * sizeof(XMFLOAT3),
            m_CurrNormals.data(), (uint32_t)m_CurrNormals.size() * sizeof(XMFLOAT3));
        deviceContext->Unmap(m_Model.meshdatas[0].m_pNormals.Get(), 0);
    }

    GameObject::Draw(deviceContext, effect);
}


std::unique_ptr<EffectHelper> GpuWaves::m_pEffectHelper = nullptr;

void GpuWaves::InitResource(ID3D11Device* device,
    uint32_t rows, uint32_t cols, float texU, float texV,
    float timeStep, float spatialStep, float waveSpeed, float damping, float flowSpeedX, float flowSpeedY)
{
    if (!m_pEffectHelper)
    {
        m_pEffectHelper = std::make_unique<EffectHelper>();
        ComPtr<ID3DBlob> blob;
        HR(D3DReadFileToBlob(L"Shaders\\Cache\\WavesDisturb.cso", blob.ReleaseAndGetAddressOf()));
        HR(m_pEffectHelper->AddShader("WavesDisturb", device, blob.Get()));

        HR(D3DReadFileToBlob(L"Shaders\\Cache\\WavesUpdate.cso", blob.ReleaseAndGetAddressOf()));
        HR(m_pEffectHelper->AddShader("WavesUpdate", device, blob.Get()));

        EffectPassDesc passDesc;
        passDesc.nameCS = "WavesDisturb";
        HR(m_pEffectHelper->AddEffectPass("WavesDisturb", device, &passDesc));
        passDesc.nameCS = "WavesUpdate";
        HR(m_pEffectHelper->AddEffectPass("WavesUpdate", device, &passDesc));
    }

    Waves::InitResource(device, rows, cols, texU, texV, 
        timeStep, spatialStep, 
        waveSpeed, damping, 
        flowSpeedX, flowSpeedY, false);

    m_pPrevSolutionTexture = std::make_unique<Texture2D>(device, cols, rows, DXGI_FORMAT_R32_FLOAT, 1,
        D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS);
    m_pCurrSolutionTexture = std::make_unique<Texture2D>(device, cols, rows, DXGI_FORMAT_R32_FLOAT, 1,
        D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS);
    m_pNextSolutionTexture = std::make_unique<Texture2D>(device, cols, rows, DXGI_FORMAT_R32_FLOAT, 1,
        D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS);

}

void GpuWaves::Update(ID3D11DeviceContext* deviceContext, float dt)
{
    m_AccumulateTime += dt;
    auto& texOffset = m_Model.materials[0].Get<XMFLOAT2>("$TexOffset");
    texOffset.x += m_FlowSpeedX * dt;
    texOffset.y += m_FlowSpeedY * dt;

    // 累積時間が時間ステップを超えたときのみ更新
    if (m_AccumulateTime > m_TimeStep / 3) 
    {
        m_pEffectHelper->GetConstantBufferVariable("g_WaveConstant0")->SetFloat(m_K1);
        m_pEffectHelper->GetConstantBufferVariable("g_WaveConstant1")->SetFloat(m_K2);
        m_pEffectHelper->GetConstantBufferVariable("g_WaveConstant2")->SetFloat(m_K3);

        m_pEffectHelper->SetUnorderedAccessByName("g_PrevSolInput", m_pPrevSolutionTexture->GetUnorderedAccess(), 0);
        m_pEffectHelper->SetUnorderedAccessByName("g_CurrSolInput", m_pCurrSolutionTexture->GetUnorderedAccess(), 0);
        m_pEffectHelper->SetUnorderedAccessByName("g_Output", m_pNextSolutionTexture->GetUnorderedAccess(), 0);
        auto pPass = m_pEffectHelper->GetEffectPass("WavesUpdate");
        pPass->Apply(deviceContext);
        pPass->Dispatch(deviceContext, m_NumCols, m_NumRows);

        // Clear
        ID3D11UnorderedAccessView* nullUAVs[3]{};
        deviceContext->CSSetUnorderedAccessViews(0, 3, nullUAVs, nullptr);

        //
        // 次回の更新のためにバッファをPing-pong交換する  
        // 前回のシミュレーション用バッファは次回シミュレーションの出力バッファとして使用しない  
        // 現在のシミュレーション用バッファは前回のバッファとして使用  
        // 次回のシミュレーション用バッファは現在のバッファと交換される
        //
        m_pCurrSolutionTexture.swap(m_pNextSolutionTexture);
        m_pPrevSolutionTexture.swap(m_pNextSolutionTexture);
        // TimeReset
        m_AccumulateTime = 0.0f;        
    }
}

void GpuWaves::Disturb(ID3D11DeviceContext* deviceContext, uint32_t i, uint32_t j, float magnitude)
{
    
    m_pEffectHelper->GetConstantBufferVariable("g_DisturbMagnitude")->SetFloat(magnitude);
    uint32_t idx[2] = { j, i };
    m_pEffectHelper->GetConstantBufferVariable("g_DisturbIndex")->SetUIntVector(2, idx);

    m_pEffectHelper->SetUnorderedAccessByName("g_Output", m_pCurrSolutionTexture->GetUnorderedAccess(), 0);
    m_pEffectHelper->GetEffectPass("WavesDisturb")->Apply(deviceContext);
    
    deviceContext->Dispatch(1, 1, 1);

    // 清除绑定
    ID3D11UnorderedAccessView* nullUAVs[]{ nullptr };
    deviceContext->CSSetUnorderedAccessViews(m_pEffectHelper->MapUnorderedAccessSlot("g_Output"), 1, nullUAVs, nullptr);

}

void GpuWaves::Draw(ID3D11DeviceContext* deviceContext, BasicEffect& effect)
{

    effect.SetTextureDisplacement(m_pCurrSolutionTexture->GetShaderResource());
    effect.SetWavesStates(true, m_SpatialStep);

    GameObject::Draw(deviceContext, effect);

    // Clear
    effect.SetTextureDisplacement(nullptr);
    effect.SetWavesStates(false);
    effect.Apply(deviceContext);
}