#pragma once
#include "Object.h"
#include "Matrix4.h"
#include "Material.h"

/*
 * Objeto definido por uma FORMA CANONICA + uma matriz 4x4 (modelo -> mundo).
 *
 * intersect():
 *   1. leva o raio ao espaco do objeto com a inversa da matriz
 *      (a direcao NAO e normalizada, assim o parametro t e o mesmo no mundo);
 *   2. chama intersectLocal() da forma canonica;
 *   3. leva a normal ao mundo pela transposta da inversa e normaliza.
 *
 * Por isso translacao, rotacao, escala, cisalhamento e espelho usam o mesmo codigo.
 */
class Primitive: public Object{
    Matrix4  model_;            // objeto -> mundo
    Matrix4  inverse_;          // mundo  -> objeto
    Matrix4  inverseTranspose_; // para as normais
    Material material_;

protected:
    // Interseccao na forma canonica. 'direction' pode NAO ter comprimento 1.
    // Deve preencher t, normal (nao precisa normalizar), u e v (em espaco do objeto).
    virtual bool intersectLocal(const Vector3& origin,const Vector3& direction,
                                float tMin,float tMax,HitRecord& hit)const=0;
    virtual void localBounds(Vector3& mn,Vector3& mx)const=0;

public:
    explicit Primitive(const Material& m);

    // Lanca std::runtime_error se a matriz nao tiver inversa (escala 0, por exemplo)
    void setTransform(const Matrix4& model);
    const Matrix4&  transform()const{return model_;}
    const Material& material()const{return material_;}
    void setMaterial(const Material& m){material_=m;}

    bool intersect(const Ray&,float,float,HitRecord&)const override;
    void worldBounds(Vector3& mn,Vector3& mx)const override;
};
