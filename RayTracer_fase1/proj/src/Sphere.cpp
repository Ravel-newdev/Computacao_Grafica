#include "Sphere.h"
#include <algorithm>
#include <cmath>

namespace{ constexpr float kPi = 3.14159265358979323846f; }

Sphere::Sphere(const Material& m):Primitive(m){}

Sphere::Sphere(const Vector3& c,float r,const Material& m):Primitive(m){
    setTransform(Matrix4::translation(c.x,c.y,c.z)*Matrix4::scale(r,r,r));
}

void Sphere::localBounds(Vector3& mn,Vector3& mx)const{
    mn = Vector3(-1,-1,-1);
    mx = Vector3( 1, 1, 1);
}

bool Sphere::intersectLocal(const Vector3& o,const Vector3& d,float tMin,float tMax,HitRecord& hit)const{
    // A conta do 2o grau e feita em double: com o objeto pequeno e longe da camera,
    // as coordenadas locais ficam grandes e em float b*b - a*c perde a precisao
    // (aparecem pontinhos escuros de "acne de sombra").
    double a    = double(d.x)*d.x + double(d.y)*d.y + double(d.z)*d.z;
    double hb   = double(o.x)*d.x + double(o.y)*d.y + double(o.z)*d.z;
    double c    = double(o.x)*o.x + double(o.y)*o.y + double(o.z)*o.z - 1.0;
    double disc = hb*hb-a*c;
    if(disc<0.0 || a<1e-20) return false;

    double s  = std::sqrt(disc);
    double td = (-hb-s)/a;
    if(td<tMin||td>tMax){
        td = (-hb+s)/a;
        if(td<tMin||td>tMax) return false;
    }
    float t = float(td);

    Vector3 p = o+d*t;
    hit.t      = t;
    hit.point  = p;
    hit.normal = p;                                   // esfera unitaria: normal = ponto
    hit.u      = 0.5f + std::atan2(p.z,p.x)/(2.f*kPi);
    hit.v      = 0.5f - std::asin(std::clamp(p.y,-1.f,1.f))/kPi;
    return true;
}
