#ifndef GAMEAPP_H
#define GAMEAPP_H

#include <d3dApp.h>
#include <random>
#include <WinMin.h>
#include <CameraController.h>
#include <RenderStates.h>
#include <GameObject.h>
#include <Texture2D.h>
#include <Buffer.h>
#include <Collision.h>
#include <ModelManager.h>
#include <TextureManager.h>
#include "ParticleManager.h"
#include "Effects.h"

struct Particle {
    DirectX::XMFLOAT3 pos;
    float time;
    DirectX::XMFLOAT3 vel;
    UINT type;
};

struct numParticles {
    UINT g_numParticles;
    UINT g_pad;
    UINT g_pad1;
    UINT g_pad2;
};

class GameApp : public D3DApp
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

    void CreateRandomTrees();
    void InitParticleBuffer();
    void InitParticleFire1();
private:

    TextureManager m_TextureManager;
    ModelManager m_ModelManager;

    std::unique_ptr<Depth2D> m_pDepthTexture;                           

    GameObject m_Trees;										            
    GameObject m_Ground;										                        
    std::unique_ptr<Buffer> m_pInstancedBuffer;                         
    GameObject m_Skybox;                                                

    ParticleManager m_Rain;                                             
    ParticleManager m_Fire;                                            

    BasicEffect m_BasicEffect;								            
    SkyboxEffect m_SkyboxEffect;                                        
    ParticleEffect m_RainEffect;                                        
    ParticleEffect m_FireEffect;                                        

    std::unique_ptr<Texture2D> m_pLitTexture;                           

    std::shared_ptr<FirstPersonCamera> m_pCamera;				        
    FirstPersonCameraController m_CameraController;                     

    // m_InsFire
    std::unique_ptr<StructuredBuffer<Particle>> m_pParticlePool;
    std::unique_ptr<AppendConsumeBuffer<Particle>> m_pDeadlistMain;
    std::unique_ptr<AppendConsumeBuffer<Particle>> m_pCurrParticleBuffer;
    std::unique_ptr<AppendConsumeBuffer<Particle>> m_pNewParticleBuffer;
    std::unique_ptr<Buffer> m_pParticleCBuffer;
    std::unique_ptr<Buffer> m_pRenderBuffer;

    // m_InsFire1
    std::unique_ptr<AppendConsumeBuffer<Particle>> m_pDeadlistMain1;
    std::unique_ptr<AppendConsumeBuffer<Particle>> m_pCurrParticleBuffer1;
    std::unique_ptr<AppendConsumeBuffer<Particle>> m_pNewParticleBuffer1;
    std::unique_ptr<Buffer> m_pParticleCBuffer1;
    std::unique_ptr<Buffer> m_pRenderBuffer1;

    InstancedParticleEffect m_InsFire;
    InstancedParticleEffect m_InsFire1;
    bool m_isFirstTime = true;
    float m_deltaTime = 0.0f;
    float m_deltaTime1 = 0.0f;
    uint32_t m_maxParticles = 10000;
    uint32_t m_DeadListCount = 512;
    uint32_t m_ParticleCounter = 0;

    DirectX::XMFLOAT4 m_ConsumerPos = DirectX::XMFLOAT4(0.0f, -10.0f, 0.0f, 1.0f);
    DirectX::XMFLOAT4 m_EmitterPos = DirectX::XMFLOAT4(5.0f, 5.0f, 0.0f, 1.0f);
};

#endif