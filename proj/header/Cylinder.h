#pragma once
#include "Primitive.h"

// Forma canonica: cilindro de raio 1, eixo y, base em y=0 e topo em y=1, COM tampas.
class Cylinder: public Primitive{
protected:
    bool intersectLocal(const Vector3&,const Vector3&,float,float,HitRecord&)const override;
    void localBounds(Vector3& mn,Vector3& mx)const override;
public:
    explicit Cylinder(const Material&);
};
