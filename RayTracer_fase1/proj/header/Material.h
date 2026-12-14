#pragma once
#include "Color.h"
#include "Texture.h"

class Material{
public:
    const Texture* texture = nullptr;
    float repeatU = 1.f, repeatV = 1.f;   // quantas vezes a textura se repete em u e v
    Color ka,kd,ks;
    float shininess;
    Material();
    Material(const Color&, const Color&, const Color&,float);
};
