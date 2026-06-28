
#ifndef EFFECTS_H
#define EFFECTS_H

#include <IEffect.h>
#include <Material.h>
#include <MeshData.h>

class ForwardEffect : public IEffect, public IEffectTransform,
    public IEffectMaterial, public IEffectMeshData
{
public:
    ForwardEffect();
    virtual ~ForwardEffect() override;

    ForwardEffect(ForwardEffect&& moveFrom) noexcept;
    ForwardEffect& operator=(ForwardEffect&& moveFrom) noexcept;

    static ForwardEffect& Get();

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
    // ForwardEffect
    //

    // 0: Cascaded Shadow Map
    // 1: Variance Shadow Map
    // 2: Exponmential Shadow Map
    // 3: Exponential Variance Shadow Map 2-Component
    // 4: Exponential Variance Shadow Map 4-Component
    void SetShadowType(int type);

    void Set16BitFormatShadow(bool enable);
    void SetCascadeLevels(int cascadeLevels);
    void SetCascadeBlendArea(float blendArea);

    void SetCascadeVisulization(bool enable);
    void SetCascadeBlendEnabled(bool enable);
    void SetCascadeIntervalSelectionEnabled(bool enable);

    void SetCascadeOffsets(const DirectX::XMFLOAT4 offsets[8]);
    void SetCascadeScales(const DirectX::XMFLOAT4 scales[8]);
    void SetCascadeFrustumsEyeSpaceDepths(const float depths[8]);

    void SetPCFKernelSize(int size);
    void SetPCFDepthBias(float bias);

    void SetShadowSize(int size);
    void SetShadowTextureArray(ID3D11ShaderResourceView* shadow);
    void XM_CALLCONV SetShadowViewMatrix(DirectX::FXMMATRIX ShadowView);
    void SetLightDir(const DirectX::XMFLOAT3& dir);

    void SetVSMSampler(ID3D11SamplerState* sampler);
    void SetLightBleedingReduction(float value);
    void SetMagicPower(float power);

    void SetPosExponent(float posExp);
    void SetNegExponent(float negExp);

    void SetRenderDefault(bool reversedZ = false);
  
    void SetRenderPreZPass(bool reversedZ = false);

    void Apply(ID3D11DeviceContext* deviceContext) override;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

class ShadowEffect : public IEffect, public IEffectTransform,
    public IEffectMaterial, public IEffectMeshData
{
public:
    ShadowEffect();
    virtual ~ShadowEffect() override;

    ShadowEffect(ShadowEffect&& moveFrom) noexcept;
    ShadowEffect& operator=(ShadowEffect&& moveFrom) noexcept;

    static ShadowEffect& Get();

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
    // ShadowEffect
    //

    // 深度のみ描画
    void SetRenderDepthOnly();
    
    void SetRenderDefault();

    // アルファクリップ付きの描画
    void SetRenderAlphaClip(float alphaClipValue);
    void SetRenderAlphaClipDSV(float alphaClipValue);

    // VSM のレンダリング
    void RenderVarianceShadow(ID3D11DeviceContext* deviceContext,
        ID3D11ShaderResourceView* input,
        ID3D11RenderTargetView* output,
        const D3D11_VIEWPORT& vp);

    // ESM のレンダリング
    void RenderExponentialShadow(ID3D11DeviceContext* deviceContext,
        ID3D11ShaderResourceView* input,
        ID3D11RenderTargetView* output,
        const D3D11_VIEWPORT& vp,
        float magic_power);

    // EVSM のレンダリング
    void RenderExponentialVarianceShadow(ID3D11DeviceContext* deviceContext,
        ID3D11ShaderResourceView* input,
        ID3D11RenderTargetView* output,
        const D3D11_VIEWPORT& vp,
        float posExp, float* optNegExp = nullptr);

    // 深度マップをテクスチャへ描画
    void RenderDepthToTexture(ID3D11DeviceContext* deviceContext,
        ID3D11ShaderResourceView* input,
        ID3D11RenderTargetView* output,
        const D3D11_VIEWPORT& vp);

    void Set16BitFormatShadow(bool enable);

    // size: 奇数, 3-15
    void SetBlurKernelSize(int size);
    void SetBlurSigma(float sigma);

    // input と outputのサイズを一致する必要がある
    void GaussianBlurX(
        ID3D11DeviceContext* deviceContext,
        ID3D11ShaderResourceView* input,
        ID3D11RenderTargetView* output,
        const D3D11_VIEWPORT& vp);

    // input と outputのサイズを一致する必要がある
    void GaussianBlurY(
        ID3D11DeviceContext* deviceContext,
        ID3D11ShaderResourceView* input,
        ID3D11RenderTargetView* output,
        const D3D11_VIEWPORT& vp);

    // input と outputのサイズを一致する必要がある
    void LogGaussianBlur(
        ID3D11DeviceContext* deviceContext,
        ID3D11ShaderResourceView* input,
        ID3D11RenderTargetView* output,
        const D3D11_VIEWPORT& vp);

    // 各種定数バッファをGPUに適用
    void Apply(ID3D11DeviceContext* deviceContext) override;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

class SkyboxEffect : public IEffect, public IEffectTransform,
    public IEffectMeshData, public IEffectMaterial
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

    // Depth Buffer 設定
    void SetDepthTexture(ID3D11ShaderResourceView* depthTexture);
    // Sceneの最終ライティング結果
    void SetLitTexture(ID3D11ShaderResourceView* litTexture);
    // MSAAレベルの設定
    void SetMsaaSamples(UINT msaaSamples);

    //
    // IEffect
    //

    // 各種定数バッファをGPUに適用
    void Apply(ID3D11DeviceContext* deviceContext) override;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};


#endif
