#pragma once
#include <string>
#include "Ray.h"
#include "HitRecord.h"

class Object{
    std::string name_ = "objeto";
public:
    virtual ~Object() = default;
    virtual bool intersect(const Ray&, float, float, HitRecord&)const=0;

    // Caixa envolvente alinhada aos eixos, em coordenadas do MUNDO (conservadora).
    // Usada para avisar quando um objeto sai do primeiro octante.
    virtual void worldBounds(Vector3& mn,Vector3& mx)const=0;

    // Nome do objeto (aparece no pick)
    const std::string& name()const{return name_;}
    void setName(const std::string& n){name_=n;}
};
