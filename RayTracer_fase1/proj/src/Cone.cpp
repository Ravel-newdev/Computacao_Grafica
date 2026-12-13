#include "Cone.h"
#include <cmath>

namespace{ constexpr float kPi = 3.14159265358979323846f; }

Cone::Cone(const Material& m):Primitive(m){}

void Cone::localBounds(Vector3& mn,Vector3& mx)const{
    mn = Vector3(-1,0,-1);
    mx = Vector3( 1,1, 1);
}

bool Cone::intersectLocal(const Vector3& o,const Vector3& d,float tMin,float tMax,HitRecord& hit)const{
    float   best  = tMax;
    bool    found = false;
    Vector3 bestN;

    auto consider = [&](float t,const Vector3& n){
        if(t>=tMin && t<=best){ best=t; bestN=n; found=true; }
    };

    // ---- superficie lateral: x^2 + z^2 = (1-y)^2, 0 <= y <= 1 ----
    // Com k = 1 - o.y:  a t^2 + 2 b t + c = 0
    float k = 1.f - o.y;
    float a = d.x*d.x + d.z*d.z - d.y*d.y;
    float b = o.x*d.x + o.z*d.z + k*d.y;
    float c = o.x*o.x + o.z*o.z - k*k;

    auto side = [&](float t){
        float y = o.y + t*d.y;
        if(y<0.f || y>1.f) return;                       // descarta o cone "de cima"
        float x = o.x+t*d.x, z = o.z+t*d.z;
        Vector3 n(x,1.f-y,z);                            // gradiente de x^2+z^2-(1-y)^2
        if(n.length()<1e-8f) n = Vector3(0,1,0);         // exatamente no vertice
        consider(t,n);
    };

    if(std::fabs(a)>1e-12f){
        float disc = b*b - a*c;
        if(disc>=0.f){
            float s = std::sqrt(disc);
            side((-b-s)/a);
            side((-b+s)/a);
        }
    }else if(std::fabs(b)>1e-12f){                       // raio paralelo a uma geratriz
        side(-c/(2.f*b));
    }

    // ---- base: y = 0, normal -y ----
    if(std::fabs(d.y)>1e-12f){
        float t = -o.y/d.y;
        float x = o.x+t*d.x, z = o.z+t*d.z;
        if(x*x+z*z<=1.f) consider(t,Vector3(0,-1,0));
    }

    if(!found) return false;

    Vector3 p = o+d*best;
    hit.t      = best;
    hit.point  = p;
    hit.normal = bestN;
    if(bestN.y<0.f){ hit.u = 0.5f+0.5f*p.x;                       hit.v = 0.5f+0.5f*p.z; }
    else           { hit.u = 0.5f+std::atan2(p.z,p.x)/(2.f*kPi);  hit.v = p.y; }
    return true;
}
