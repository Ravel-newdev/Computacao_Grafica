#pragma once
#include <string>
#include "Ray.h"
#include "HitRecord.h"

class Object{
    std::string name_ = "objeto";
    std::string kind_ = "?";
    std::string materialName_ = "?";
public:
    virtual ~Object() = default;
    virtual bool intersect(const Ray&, float, float, HitRecord&)const=0;

    // Caixa envolvente alinhada aos eixos, em coordenadas do MUNDO (conservadora).
    // Usada para avisar quando um objeto sai do primeiro octante.
    virtual void worldBounds(Vector3& mn,Vector3& mx)const=0;

    // Informacoes mostradas pelo pick: nome, tipo (sphere, cone...) e material
    const std::string& name()const{return name_;}
    void setName(const std::string& n){name_=n;}
    const std::string& kind()const{return kind_;}
    void setKind(const std::string& k){kind_=k;}
    const std::string& materialName()const{return materialName_;}
    void setMaterialName(const std::string& m){materialName_=m;}
};
