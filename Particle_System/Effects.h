#ifndef EFFECTS_H
#define EFFECTS_H

#include <memory>
#include <LightHelper.h>
#include <RenderStates.h>

#include <GameObject.h>

#include <Buffer.h>
#include <IEffect.h>
#include <Material.h>
#include <MeshData.h>
#include <LightHelper.h>

class BasicEffect : public IEffect, public IEffectTransform,
    public IEffectMaterial, public IEffectMeshData
{
public:
    struct InstancedData
    {
        DirectX::XMFLOAT4X4 world;
        DirectX::XMFLOAT4X4 worldInvTranspose;
    };

public:
    BasicEffect();
    virtual ~BasicEffect() override;

    BasicEffect(BasicEffect&& moveFrom) noexcept;
    BasicEffect& operator=(BasicEffect&& moveFrom) noexcept;

    static BasicEffect& Get();

    bool InitAll(ID3D11Device* device);

    //
    // IEffectTransform
    //

    void XM_CALLCONV SetWorldMatrix(DirectX::FXMMATRIX W) override;
    void XM_CALLCONV SetViewMatrix(DirectX::FXMMATRIX V) override;
    void XM_CALLCONV SetProjMatrix(DirectX::FXMMATRIX P) override;

    //
    // IEffectMaterial
    //

    void SetMaterial(const Material& material) override;

    //
    // IEffectMeshData
    //

    MeshDataInput GetInputData(const MeshData& meshData) override;

    //
    // BasicEffect
    //

    void SetRenderDefault();

    void DrawInstanced(ID3D11DeviceContext* deviceContext, Buffer& instancedBuffer, const GameObject& object, uint32_t numObjects);

    static const int maxLights = 5;

    void SetDirLight(uint32_t pos, const DirectionalLight& dirLight);
    void SetPointLight(uint32_t pos, const PointLight& pointLight);
    void SetSpotLight(uint32_t pos, const SpotLight& spotLight);

    void SetEyePos(const DirectX::XMFLOAT3& eyePos);

    void SetFogState(bool isOn);
    void SetFogStart(float fogStart);
    void SetFogColor(const DirectX::XMFLOAT4& fogColor);
    void SetFogRange(float fogRange);

    void Apply(ID3D11DeviceContext* deviceContext) override;
private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

class SkyboxEffect : public IEffect, public IEffectTransform,
    public IEffectMaterial, public IEffectMeshData
{
public:
    SkyboxEffect();
    virtual ~SkyboxEffect() override;

    SkyboxEffect(SkyboxEffect&& moveFrom) noexcept;
    SkyboxEffect& operator=(SkyboxEffect&& moveFrom) noexcept;

    static SkyboxEffect& Get();

    bool InitAll(ID3D11Device* device);


    //
    // IEffectTransform
    //

    // いらない
    void XM_CALLCONV SetWorldMatrix(DirectX::FXMMATRIX W) override;

    void XM_CALLCONV SetViewMatrix(DirectX::FXMMATRIX V) override;
    void XM_CALLCONV SetProjMatrix(DirectX::FXMMATRIX P) override;

    //
    // IEffectMaterial
    //

    void SetMaterial(const Material& material) override;

    //
    // IEffectMeshData
    //

    MeshDataInput GetInputData(const MeshData& meshData) override;

    // 
    // SkyboxEffect
    //

    void SetRenderDefault();

    void SetDepthTexture(ID3D11ShaderResourceView* depthTexture);

    void SetLitTexture(ID3D11ShaderResourceView* litTexture);

    //
    // IEffect
    //

    void Apply(ID3D11DeviceContext* deviceContext) override;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;

};

class ParticleEffect : public IEffect
{
public:
    struct VertexParticle
    {
        DirectX::XMFLOAT3 initialPos;
        DirectX::XMFLOAT3 initialVel;
        DirectX::XMFLOAT2 size;
        float age;
        uint32_t type;
    };

    struct InputData
    {
        ID3D11InputLayout* pInputLayout;
        D3D11_PRIMITIVE_TOPOLOGY topology;
        uint32_t stride;
        uint32_t offset;
    };

public:
    ParticleEffect();
    virtual ~ParticleEffect() override;

    ParticleEffect(ParticleEffect&& moveFrom) noexcept;
    ParticleEffect& operator=(ParticleEffect&& moveFrom) noexcept;

    bool InitAll(ID3D11Device* device, std::wstring_view filename);

    // vertexCount が 0 の場合は DrawAuto を使用する
    void RenderToVertexBuffer(
        ID3D11DeviceContext* deviceContext,
        ID3D11Buffer* input,
        ID3D11Buffer* output,
        uint32_t vertexCount = 0);

    InputData SetRenderDefault();

    void XM_CALLCONV SetViewMatrix(DirectX::FXMMATRIX V);
    void XM_CALLCONV SetProjMatrix(DirectX::FXMMATRIX P);

    void SetEyePos(const DirectX::XMFLOAT3& eyePos);

    void SetGameTime(float t);
    void SetTimeStep(float step);

    void SetEmitDir(const DirectX::XMFLOAT3& dir);
    void SetEmitPos(const DirectX::XMFLOAT3& pos);

    void SetEmitInterval(float t);
    void SetAliveTime(float t);

    void SetAcceleration(const DirectX::XMFLOAT3& accel);

    void SetTextureInput(ID3D11ShaderResourceView* textureInput);
    void SetTextureRandom(ID3D11ShaderResourceView* textureRandom);

    void SetRasterizerState(ID3D11RasterizerState* rasterizerState);
    void SetBlendState(ID3D11BlendState* blendState, const float blendFactor[4], uint32_t sampleMask);
    void SetDepthStencilState(ID3D11DepthStencilState* depthStencilState, UINT stencilRef);

    // 
    // IEffect
    //

    void Apply(ID3D11DeviceContext* deviceContext) override;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;

};

class InstancedParticleEffect :public IEffect, public IEffectTransform
{
public:
    InstancedParticleEffect();
    virtual ~InstancedParticleEffect() override;

    InstancedParticleEffect(InstancedParticleEffect&& moveFrom) noexcept;
    InstancedParticleEffect& operator=(InstancedParticleEffect&& moveFrom) noexcept;

    bool InitAll(ID3D11Device* device);

    //
    // IEffectTransform
    //
    void XM_CALLCONV SetWorldMatrix(DirectX::FXMMATRIX W) override;
    void XM_CALLCONV SetViewMatrix(DirectX::FXMMATRIX V) override;
    void XM_CALLCONV SetProjMatrix(DirectX::FXMMATRIX P) override;

    void SetParticleTexture(ID3D11ShaderResourceView* textureInput);
    void SetTransformMatrix();
    void SetConsumerPosition(const DirectX::XMFLOAT4& pos);
    void SetEmitterPosition(const DirectX::XMFLOAT4& pos);
    void SetTimeFactor(const float factor);

    void InitParticle(ID3D11DeviceContext* deviceContext, ID3D11UnorderedAccessView* currBuffer, ID3D11UnorderedAccessView* newBuffer, ID3D11UnorderedAccessView* deadList, uint32_t deadListCount);
    void UpdateParticle(ID3D11DeviceContext* deviceContext, ID3D11Buffer* dstCbuffer, ID3D11Buffer* renderBuffer,
        ID3D11UnorderedAccessView* currBuffer, ID3D11UnorderedAccessView* newBuffer, ID3D11UnorderedAccessView* deadList, uint32_t num);
    void InjectParticle(ID3D11DeviceContext* deviceContext, ID3D11UnorderedAccessView* currBuffer, ID3D11UnorderedAccessView* deadList);
    void RenderParticle(ID3D11DeviceContext* deviceContext, ID3D11Buffer* renderBuffer, ID3D11ShaderResourceView* srv);


    // 
    // IEffect
    //

    void Apply(ID3D11DeviceContext* deviceContext) override;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

#endif