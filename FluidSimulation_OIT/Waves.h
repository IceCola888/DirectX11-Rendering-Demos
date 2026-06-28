#ifndef WAVERENDER_H
#define WAVERENDER_H

#include <GameObject.h>
#include <EffectHelper.h>
#include <Texture2D.h>
#include "Effects.h"
#include <string>
#include <ModelManager.h>

class Waves :public GameObject
{
public:
	template<class T>
	using ComPtr = Microsoft::WRL::ComPtr<T>;

	uint32_t RowCount() const;
	uint32_t ColumnCount() const;

	Model* GetModel() { return &m_Model; }

protected:
	
	Waves() = default;
	~Waves() = default;
	
	Waves(const Waves&) = delete;
	Waves& operator=(const Waves&) = delete;
	Waves(Waves&&) = default;
	Waves& operator=(Waves&&) = default;

	void InitResource(
		ID3D11Device* device,
		uint32_t rows,                  // 頂点の行
		uint32_t cols,                  // 頂点の列
		float texU,                     // テクスチャU方向の最大値
		float texV,                     // テクスチャV方向の最大値
		float timeStep,                 // 時間Step
		float spatialStep,              // 空間Step
		float waveSpeed,                // 波の速さ
		float damping,                  // 粘性減衰力
		float flowSpeedX,               // 水流X方向の速度
		float flowSpeedY,               // 水流Y方向の速度
		bool cpuWrite);                 

private:
	void SetModel(const Model* pModel) {}

protected:
	uint32_t m_NumRows = 0;                
	uint32_t m_NumCols = 0;                
	DirectX::XMFLOAT2 m_TexOffset{};

	float m_TexU = 0.0f;
	float m_TexV = 0.0f;

	float m_FlowSpeedX = 0.0f;          // 水流X方向の速度
	float m_FlowSpeedY = 0.0f;          // 水流Y方向の速度
	float m_TimeStep = 0.0f;            // 時間Step
	float m_SpatialStep = 0.0f;         // 空間Step
	float m_AccumulateTime = 0.0f;      // Timer

	Model m_Model;
	GeometryData m_MeshData;


	float m_K1 = 0.0f;	// 前の時点の係数
	float m_K2 = 0.0f;	// 現在の時点の係数
	float m_K3 = 0.0f;	// 現在の時点周辺の四つの点の係数
};


class CpuWaves : public Waves
{
public:
	CpuWaves() = default;
	~CpuWaves() = default;
	// コピーを禁止し、ムーブのみ許可する
	CpuWaves(const CpuWaves&) = delete;
	CpuWaves& operator=(const CpuWaves&) = delete;
	CpuWaves(CpuWaves&&) = default;
	CpuWaves& operator=(CpuWaves&&) = default;


	void InitResource(
		ID3D11Device* device,
		uint32_t rows,                  // 頂点の行
		uint32_t cols,                  // 頂点の列
		float texU,                     // テクスチャU方向の最大値
		float texV,                     // テクスチャV方向の最大値
		float timeStep,                 // 時間Step
		float spatialStep,              // 空間Step
		float waveSpeed,                // 波の速さ
		float damping,                  // 粘性減衰力
		float flowSpeedX,               // 水流X方向の速度
		float flowSpeedY);              // 水流Y方向の速度

	void Update(float dt);

	// 頂点[i][j]で高さmagnitudeの波を発生させる  
	// ただし、1 < i < rows && 1 < j < cols の範囲内でのみ発生させる
	void Disturb(uint32_t i, uint32_t j, float magnitude);
	
	void Draw(ID3D11DeviceContext* deviceContext, IEffect& effect);

private:

	std::vector<DirectX::XMFLOAT3> m_CurrSolution;      // 現在のシミュレーション結果の頂点2次元配列を1次元に展開して保存する
	std::vector<DirectX::XMFLOAT3> m_CurrNormals;       // 現在のシミュレーション結果の頂点法線2次元配列を1次元に展開して保存する
	std::vector<DirectX::XMFLOAT3> m_PrevSolution;      // 前回のシミュレーション結果の頂点位置2次元配列を1次元に展開して保存する

	bool m_isUpdated = false;                           
};

class GpuWaves :public Waves
{
public:
	GpuWaves() = default;
	~GpuWaves() = default;
	// コピーを禁止し、ムーブのみ許可する
	GpuWaves(const GpuWaves&) = delete;
	GpuWaves& operator=(const GpuWaves&) = delete;
	GpuWaves(GpuWaves&&) = default;
	GpuWaves& operator=(GpuWaves&&) = default;

	// 頂点の行数と列数は16で割り切れる必要があり、  
	// 余分な頂点が新しいスレッドグループに割り当てられないようにする
	void InitResource(
		ID3D11Device* device,
		uint32_t rows,          // 頂点の行
		uint32_t cols,          // 頂点の列
		float texU,             // テクスチャU方向の最大値
		float texV,             // テクスチャV方向の最大値
		float timeStep,         // 時間Step
		float spatialStep,      // 空間Step
		float waveSpeed,        // 波の速さ
		float damping,          // 粘性減衰力
		float flowSpeedX,       // 水流X方向の速度
		float flowSpeedY);      // 水流Y方向の速度

	void Update(ID3D11DeviceContext* deviceContext, float dt);

	// 頂点[i][j]で高さmagnitudeの波を発生させる  
	// ただし、1 < i < rows && 1 < j < cols の範囲内でのみ発生させる
	void Disturb(ID3D11DeviceContext* deviceContext, uint32_t i, uint32_t j, float magnitude);

	void Draw(ID3D11DeviceContext* deviceContext, BasicEffect& effect);

private:

	static std::unique_ptr<EffectHelper> m_pEffectHelper;

	std::unique_ptr<Texture2D> m_pNextSolutionTexture;      // 現在のシミュレーション結果の頂点2次元配列を1次元に展開して保存する
	std::unique_ptr<Texture2D> m_pCurrSolutionTexture;      // 現在のシミュレーション結果の頂点法線2次元配列を1次元に展開して保存する
	std::unique_ptr<Texture2D> m_pPrevSolutionTexture;      // 前回のシミュレーション結果の頂点位置2次元配列を1次元に展開して保存する
};
#endif