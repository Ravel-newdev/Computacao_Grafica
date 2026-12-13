#pragma once
#include "Vector3.h"
#include "Material.h"

class Object;
class HitRecord{
public:
    float   t=0;
    Vector3 point,normal;
    float   u=0,v=0;                 // coordenadas de textura (Fase de textura)
    const Material* material = nullptr;
    const Object* object=nullptr;
};
