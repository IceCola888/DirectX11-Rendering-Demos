#ifndef LIGHTHELPER_H
#define LIGHTHELPER_H

#include <cstring>
#include <DirectXMath.h>


// ディレクショナルライト
struct DirectionalLight
{
    DirectionalLight() = default;

    DirectionalLight(const DirectionalLight&) = default;
    DirectionalLight& operator=(const DirectionalLight&) = default;

    DirectionalLight(DirectionalLight&&) = default;
    DirectionalLight& operator=(DirectionalLight&&) = default;

    DirectionalLight(const DirectX::XMFLOAT4& _ambient, const DirectX::XMFLOAT4& _diffuse, const DirectX::XMFLOAT4& _specular,
        const DirectX::XMFLOAT3& _direction) :
        ambient(_ambient), diffuse(_diffuse), specular(_specular), direction(_direction), pad() {}

    DirectX::XMFLOAT4 ambient;
    DirectX::XMFLOAT4 diffuse;
    DirectX::XMFLOAT4 specular;
    DirectX::XMFLOAT3 direction;
    float pad; // 最後に浮動小数点数で埋めて、この構造体のサイズが16の倍数になるように調整し、 HLSLで配列を設定しやすくする
};

// ポイントライト
struct PointLight
{
    PointLight() = default;

    PointLight(const PointLight&) = default;
    PointLight& operator=(const PointLight&) = default;

    PointLight(PointLight&&) = default;
    PointLight& operator=(PointLight&&) = default;

    PointLight(const DirectX::XMFLOAT4& _ambient, const DirectX::XMFLOAT4& _diffuse, const DirectX::XMFLOAT4& _specular,
        const DirectX::XMFLOAT3& _position, float _range, const DirectX::XMFLOAT3& _att) :
        ambient(_ambient), diffuse(_diffuse), specular(_specular), position(_position), range(_range), att(_att), pad() {}

    DirectX::XMFLOAT4 ambient;
    DirectX::XMFLOAT4 diffuse;
    DirectX::XMFLOAT4 specular;

    DirectX::XMFLOAT3 position;
    float range;

    DirectX::XMFLOAT3 att;
    float pad; // 最後に浮動小数点数で埋めて、この構造体のサイズが16の倍数になるように調整し、 HLSLで配列を設定しやすくする
};

// スポットライト
struct SpotLight
{
    SpotLight() = default;

    SpotLight(const SpotLight&) = default;
    SpotLight& operator=(const SpotLight&) = default;

    SpotLight(SpotLight&&) = default;
    SpotLight& operator=(SpotLight&&) = default;

    SpotLight(const DirectX::XMFLOAT4& _ambient, const DirectX::XMFLOAT4& _diffuse, const DirectX::XMFLOAT4& _specular,
        const DirectX::XMFLOAT3& _position, float _range, const DirectX::XMFLOAT3& _direction,
        float _spot, const DirectX::XMFLOAT3& _att) :
        ambient(_ambient), diffuse(_diffuse), specular(_specular), 
        position(_position), range(_range), direction(_direction), spot(_spot), att(_att), pad() {}

    DirectX::XMFLOAT4 ambient;
    DirectX::XMFLOAT4 diffuse;
    DirectX::XMFLOAT4 specular;

    DirectX::XMFLOAT3 position;
    float range;

    DirectX::XMFLOAT3 direction;
    float spot;

    DirectX::XMFLOAT3 att;
    float pad; // 最後に浮動小数点数で埋めて、この構造体のサイズが16の倍数になるように調整し、 HLSLで配列を設定しやすくする
};


struct PhongMaterial
{
    PhongMaterial() = default;

    PhongMaterial(const PhongMaterial&) = default;
    PhongMaterial& operator=(const PhongMaterial&) = default;

    PhongMaterial(PhongMaterial&&) = default;
    PhongMaterial& operator=(PhongMaterial&&) = default;

    PhongMaterial(const DirectX::XMFLOAT4& _ambient, const DirectX::XMFLOAT4& _diffuse, const DirectX::XMFLOAT4& _specular,
        const DirectX::XMFLOAT4& _reflect) :
        ambient(_ambient), diffuse(_diffuse), specular(_specular), reflect(_reflect) {}

    DirectX::XMFLOAT4 ambient;
    DirectX::XMFLOAT4 diffuse;
    DirectX::XMFLOAT4 specular; 
    DirectX::XMFLOAT4 reflect;
};

struct PBRPointLight 
{
    PBRPointLight() = default;

    PBRPointLight(const PBRPointLight&) = default;
    PBRPointLight& operator=(const PBRPointLight&) = default;

    PBRPointLight(PBRPointLight&&) = default;
    PBRPointLight& operator=(PBRPointLight&&) = default;

    PBRPointLight(const DirectX::XMFLOAT3& _position, const DirectX::XMFLOAT3& _color,
        float _range, float _intensity) :
        position(_position), color(_color), range(_range), intensity(_intensity) {}

    //float3 position;
    //float intensity;

    //float3 color;
    //float range;
    DirectX::XMFLOAT3 position;
    float intensity;
    DirectX::XMFLOAT3 color;
    float range;
};

#endif
