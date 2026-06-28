#ifndef GAMEAPP_H
#define GAMEAPP_H

#include <WinMin.h>
#include <d3dApp.h>
#include <EffectHelper.h>
#include <sstream>
#include <Camera.h>
#include <CameraController.h>
#include <RenderStates.h>
#include "Effects.h"

class GameApp :public D3DApp
{
public:
    enum class TessellationMode { Triangle, Quad, BezierCurve, BezierSurface, Square };
    enum class PartitionMode { Integer, Odd, Even };
public:
    GameApp(HINSTANCE hInstance, const std::wstring& windowName, int initWidth, int initHeight);
    ~GameApp();

    bool Init();
    void OnResize();
    void UpdateScene(float dt);
    void DrawScene();

    void InitTriangle();
    void InitQuad();
    void InitBezierCurve();
    void InitBezierSurface();
    void InitSquare();

    void UpdateTriangle();
    void UpdateQuad();
    void UpdateBezierCurve();
    void UpdateBezierSurface();
    void UpdataSquare();

    void DrawTriangle();
    void DrawQuad();
    void DrawBezierCurve();
    void DrawBezierSurface();
    void DrawSquare();

private:
    bool InitResource();
    bool InitEffect();
private:
    TessellationMode m_TessellationMode = TessellationMode::Triangle;   // テセレーションのパターン（三角形、四角形、アイソラインなど）
    PartitionMode m_PartitionMode = PartitionMode::Integer;		        // テセレーションの分割方式（整数、分数、パワーなど）

    int m_ChosenBezPoint = -1;											// 現在選択中の制御点  
    ComPtr<ID3D11Buffer> m_pBezCurveVB;									// ベジエ曲線データを格納するバッファ  
    DirectX::XMFLOAT3 m_BezPoints[10] = {};								// ベジエ曲線の制御点
    float m_IsolineEdgeTess[2] = { 1.0f, 64.0f };						

    ComPtr<ID3D11Buffer> m_pTriangleVB;									// 三角形の頂点バッファ 
    float m_TriEdgeTess[3] = { 4.0f, 4.0f, 4.0f };						// 三角形の各辺のテセレーション係数  
    float m_TriInsideTess = 1.0f;										// 三角形内部のテセレーション係数

    ComPtr<ID3D11Buffer> m_pQuadVB;										// 四角形の頂点バッファ  
    float m_QuadEdgeTess[4] = { 4.0f, 4.0f, 4.0f, 4.0f };				// 四角形の各辺のテセレーション係数 
    float m_QuadInsideTess[2] = { 4.0f, 4.0f };							// 四角形内部のテセレーション係数


    ComPtr<ID3D11Buffer> m_pBezSurfaceVB;								// ベジエパッチのバッファ 
    float m_QuadPatchEdgeTess[4] = { 25.0f, 25.0f, 25.0f, 25.0f };		// ベジエパッチ各辺のテセレーション係数
    float m_QuadPatchInsideTess[2] = { 25.0f, 25.0f };					// ベジエパッチ内部のテセレーション係数 
    float m_Phi = 3.14159f / 4, m_Theta = 0.0f, m_Radius = 30.0f;		// 三人称視点カメラのパラメータ
    DirectX::XMFLOAT3 m_BezFacePoints[16] = {};

    ComPtr<ID3D11Buffer> m_pSquareVB;
    ComPtr<ID3D11Buffer> m_pSquareIB;

    ComPtr<ID3D11InputLayout> m_pInputLayout;							
    ComPtr<ID3D11RasterizerState> m_pRSWireFrame;						

    std::unique_ptr<EffectHelper> m_pEffectHelper;						
    BasicEffect m_BasicEffect;
};



#endif