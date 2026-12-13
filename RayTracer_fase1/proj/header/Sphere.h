#pragma once
#include "Primitive.h"

// Forma canonica: esfera de raio 1 centrada na origem.
class Sphere: public Primitive{
protected:
    bool intersectLocal(const Vector3&,const Vector3&,float,float,HitRecord&)const override;
    void localBounds(Vector3& mn,Vector3& mx)const override;
public:
    explicit Sphere(const Material&);
    // Atalho compativel com o formato antigo: centro + raio (= translacao * escala)
    Sphere(const Vector3& center,float radius,const Material&);
};
