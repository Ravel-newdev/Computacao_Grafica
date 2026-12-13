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
    float a    = d.dot(d);
    float hb   = o.dot(d);
    float c    = o.dot(o)-1.f;
    float disc = hb*hb-a*c;
    if(disc<0.f || a<1e-20f) return false;

    float s = std::sqrt(disc);
    float t = (-hb-s)/a;
    if(t<tMin||t>tMax){
        t = (-hb+s)/a;
        if(t<tMin||t>tMax) return false;
    }

    Vector3 p = o+d*t;
    hit.t      = t;
    hit.point  = p;
    hit.normal = p;                                   // esfera unitaria: normal = ponto
    hit.u      = 0.5f + std::atan2(p.z,p.x)/(2.f*kPi);
    hit.v      = 0.5f - std::asin(std::clamp(p.y,-1.f,1.f))/kPi;
    return true;
}
