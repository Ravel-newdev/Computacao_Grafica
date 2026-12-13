#pragma once
#include "Primitive.h"

// Forma canonica: cone de base de raio 1 em y=0 (com tampa) e vertice em y=1.
class Cone: public Primitive{
protected:
    bool intersectLocal(const Vector3&,const Vector3&,float,float,HitRecord&)const override;
    void localBounds(Vector3& mn,Vector3& mx)const override;
public:
    explicit Cone(const Material&);
};
