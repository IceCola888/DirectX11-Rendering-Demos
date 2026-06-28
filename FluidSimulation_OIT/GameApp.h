#ifndef GAMEAPP_H
#define GAMEAPP_H

#include <random>
#include <d3dApp.h>
#include "Effects.h"
#include <ModelManager.h>
#include <TextureManager.h>
#include <RenderStates.h>
#include <Texture2D.h>
#include <CameraController.h>
#include <GameObject.h>
#include <Buffer.h>
#include "Waves.h"



struct FLStaticNode
{
	uint32_t data;
	uint32_t next;
};

class GameApp :public D3DApp
{

public:
	GameApp(HINSTANCE hInstance, const std::wstring& windowName, int initWidth, int initHeight);
	~GameApp();

	bool Init();
	void OnResize();
	void UpdateScene(float dt);
	void DrawScene();

private:
	bool InitResource();

private:

	std::mt19937 m_RandEngine;									// 乱数エンジン
	std::uniform_int_distribution<uint32_t> m_RowRange;			// 行インデックス範囲
	std::uniform_int_distribution<uint32_t> m_ColRange;			// 列インデックス範囲
	std::uniform_real_distribution<float>	m_MagnitudeRange;	// 振幅の範囲

	std::shared_ptr<ThirdPersonCamera>		m_pCamera;			// Camera

	PostProcessEffect m_PostProcessEffect;
	TextureManager	  m_TextureManager;
	ModelManager	  m_ModelManager;
	BasicEffect		  m_BasicEffect;			
	 

	
	std::unique_ptr<StructuredBuffer<FLStaticNode>> m_pFLStaticNodeBuffer;// 静的リンクリストバッファ
	
	std::unique_ptr<ByteAddressBuffer>				m_pStartOffsetBuffer; // 初期オフセットバッファ

	std::unique_ptr<Depth2D>						m_pDepthTexture;      
	std::unique_ptr<Texture2D>						m_pLitTexture;        
	std::unique_ptr<Texture2D>						m_pTempTexture;	      

	GameObject m_Land;			// Land
	GameObject m_RedBox;		// RedBox
	GameObject m_YellowBox;     // YellowBox
	CpuWaves   m_CpuWaves;      
	GpuWaves   m_GpuWaves;      

	float m_BaseTime = 0.0f;									// 波の生成時間を制御

	int  m_WavesMode  = 1;                                        // 0-GPU，1-CPU
	bool m_EnabledFog = true;									
	bool m_EnabledOIT = true;                                   
	int  m_BlurMode   = 1;											// 0-Sobel, 1-Blur

	float m_BlurSigma  = 2.5f;									
	int   m_BlurRadius = 5;										
	int   m_BlurTimes  = 1;										

	// ImGui
	float m_TimeSetp	= 0.03f;
	float m_SpatialStep = 0.625f;
	float m_WaveSpeed	= 4.0f;
	float m_Damping		= 0.2f;
	float m_FlowSpeedX	= 0.05f;
	float m_FlowSpeedY	= 0.1f;
};



#endif