# DirectX11 Rendering Samples

## 開発環境

- Windows SDK バージョン: `10.0.26100.0`
- C++ 言語標準: `ISO C++17 標準`
- ビルド構成: `Release x64`


## ビルド方法

1. `FluidSimulation_OIT/FluidSimulation_OIT.sln` を Visual Studio で開きます
2. `Release x64`を選択します
3. 実行したいプロジェクトを右クリックしますを右クリックします
4. `スタートアップ プロジェクトに設定` を選択します
5. 実行して動作を確認します

## 実行方法

ビルド済みの実行ファイルを使用する場合は、以下の実行ファイルを起動してください


## FluidSimulation_OITの実行ファイル
	FluidSimulation_OIT
          |-FluidSimulation_OIT.exe
	  ....

### 操作方法: 
	マウスで右クリックを押しながら視点移動
	  FluidSimulationのパラメターを変更する際、Waves ModeでGPUをもう一度選択して、バインドする必要があります
### ScreenShots
![Preview 01](ScreenShots/wave_simulation_with_oit.gif)
![Preview 02](ScreenShots/blur.png)
![Preview 03](ScreenShots/sobel.png)

### 項目説明
水面の波表現と Order Independent Transparency を組み合わせたサンプルです。
水面は Compute Shader によって高さ場を更新し、透明オブジェクトは Per-Pixel Linked List を用いた OIT によって描画しています

### 主な実装内容は以下の通りです
- Compute Shader による水面高さ場の更新
- 外部からの Disturb 処理による波の発生
- 前フレームと現在フレームの高さ情報を用いた波の伝播計算
- RWTexture2D を用いた GPU 上での波面データ管理
- Per-Pixel Linked List による透明 Fragment の保存
- IncrementCounter と InterlockedExchange を用いた Fragment List の構築
- 深度値に基づく透明 Fragment のソート
- ソート後の Fragment を用いた Alpha Blending

![Preview 04](ScreenShots/wave00.png)
![Preview 05](ScreenShots/wave01.png)
![Preview 06](ScreenShots/OIT00.png)
![Preview 07](ScreenShots/OIT01.png)
![Preview 08](ScreenShots/OIT02.png)


## Particle_Systemの実行ファイル
	Particle_System
          |-Particle_System.exe
	  ....

### 操作方法: 
          WSADで移動、マウスで右クリックを押しながら視点移動

### ScreenShots
![Preview 01](ScreenShots/Particle00.png)
![Preview 02](ScreenShots/Particle01.png)

### 主な実装内容は以下の通りです
- Compute Shader による Particle の並列更新
AppendStructuredBuffer / ConsumeStructuredBuffer を用いたParticle Buffer の管理
- 重力源へのベクトルを用いた加速度計算
- 速度・位置・寿命の更新
- Event Horizon と寿命判定による Particle の生存管理
- Dead List による Particle の再利用
![Preview 03](ScreenShots/Particle02.png)

## Tessellationの実行ファイル
	Tessellation
          |-Tessellation.exe
	  ....

### ScreenShots
![Preview 01](ScreenShots/LOD.png)



## CSM_VSM_EVSMの実行ファイル
	CSM
	  |-CSM.exe
	  ....
### 項目説明
大規模なシーンにおける Shadow Map の精度不足を改善するため、Cascaded Shadow Mapping を実装しました。
カメラの View Frustum を奥行き方向に複数の領域へ分割し、それぞれの領域に対して個別に Light Space の Orthographic Projection Matrix を計算しています。

主に以下の問題を改善しています。
- 近距離で発生しやすい Shadow Map のエイリアシング
- Cascade ごとの Light Space Orthographic Projection の計算
- Pixel Shader 上での Cascade 選択
- PCF（Percentage Closer Filtering）によるシャドウ境界の平滑化
- Depth Bias による Shadow Acne / Peter Panning の軽減
- Shadow Map の Texel 単位に合わせた投影位置の調整によるシャドウの Flickering 軽減
- Cascade 間の境界が目立つ問題の軽減
- Near / Far Plane の調整によるシャドウ欠けと Depth Precision 低下の抑制

### 操作方法: 
          WSADで、移動ウスで右クリックを押しながら視点移動


### ScreenShots
![Preview 01](ScreenShots/EVSM00.png)
![Preview 02](ScreenShots/EVSM01.png)
![Preview 03](ScreenShots/EVSM02.jpg)
![Preview 04](ScreenShots/EVSM03.jpg)
![Preview 05](ScreenShots/EVSM04.png)
![Preview 06](ScreenShots/EVSM05.png)
![Preview 07](ScreenShots/lightCamera.png)

### 関連する主なソースファイル
1. CascadedShadowManager.cpp：      
Cascade 分割、Light Space AABB 計算、Orthographic Projection Matrix 生成、Near / Far Plane 調整    

2. CascadedShadow.hlsl：         
Cascade Selection、Shadow Map Sampling、PCF / VSM / ESM / EVSM、Cascade Blending