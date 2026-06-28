#ifndef GAMEAPP_H
#define GAMEAPP_H

#include <random>
#include <WinMin.h>
#include <d3dApp.h>
#include "Effects.h"
#include <CameraController.h>
#include <RenderStates.h>
#include <GameObject.h>
#include <Texture2D.h>
#include <Buffer.h>
#include <Collision.h>
#include <ModelManager.h>
#include <TextureManager.h>
#include "CascadedShadowManager.h"


class GameApp : public D3DApp
{

public:
    GameApp(HINSTANCE hInstance, const std::wstring& windowName, int initWidth = 1280, int initHeight = 720);
    ~GameApp();

    bool Init();
    void OnResize();
    void UpdateScene(float dt);
    void DrawScene();

private:
    bool InitResource();

    void RenderShadowForAllCascades();
    void RenderForward();
    void RenderSkybox();

private:

    // GPUTimers
    GpuTimer m_GpuTimer_Shadow;
    GpuTimer m_GpuTimer_Lighting;
    GpuTimer m_GpuTimer_Skybox;

    // Effects
    ForwardEffect m_ForwardEffect;				                    // 前向渲染特效
    ShadowEffect m_ShadowEffect;					                // 阴影特效
    SkyboxEffect m_SkyboxEffect;			                        // 天空盒特效

    // GameObjects
    GameObject m_Powerplant;										// 发电厂模型
    GameObject m_Cube;
    GameObject m_Tree;												// 测试
    GameObject m_Skybox;											// 天空盒模型
    // MSAA
    int m_MsaaSamples = 1;

    // Resources
    TextureManager m_TextureManager;                                // 纹理读取管理
    ModelManager m_ModelManager;									// 模型读取管理
    std::unique_ptr<Texture2DMS> m_pLitBuffer;                      // 场景渲染缓冲区
    std::unique_ptr<Depth2DMS> m_pDepthBuffer;                      // 深度缓冲区
    std::unique_ptr<Texture2D> m_pDebugShadowBuffer;				// 调试用shadow map纹理

    // Cameras
    std::shared_ptr<Camera> m_pViewerCamera;						// 用户摄像机
    std::shared_ptr<Camera> m_pLightCamera;							// 光源摄像机
    FirstPersonCameraController m_FPSCameraController;				// 摄像机控制器

    // Shadow
    CascadedShadowManager m_CSManager;
    bool m_DebugShadow = false;


};


#endif