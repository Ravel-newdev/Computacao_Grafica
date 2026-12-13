#include "Cylinder.h"
#include <cmath>

namespace{ constexpr float kPi = 3.14159265358979323846f; }

Cylinder::Cylinder(const Material& m):Primitive(m){}

void Cylinder::localBounds(Vector3& mn,Vector3& mx)const{
    mn = Vector3(-1,0,-1);
    mx = Vector3( 1,1, 1);
}

bool Cylinder::intersectLocal(const Vector3& o,const Vector3& d,float tMin,float tMax,HitRecord& hit)const{
    float   best  = tMax;
    bool    found = false;
    Vector3 bestN;

    auto consider = [&](float t,const Vector3& n){
        if(t>=tMin && t<=best){ best=t; bestN=n; found=true; }
    };

    // ---- superficie lateral: x^2 + z^2 = 1, 0 <= y <= 1 ----
    float a = d.x*d.x + d.z*d.z;
    if(a>1e-12f){
        float b    = o.x*d.x + o.z*d.z;
        float c    = o.x*o.x + o.z*o.z - 1.f;
        float disc = b*b - a*c;
        if(disc>=0.f){
            float s = std::sqrt(disc);
            for(float t : {(-b-s)/a,(-b+s)/a}){
                float y = o.y + t*d.y;
                if(y>=0.f && y<=1.f)
                    consider(t,Vector3(o.x+t*d.x,0.f,o.z+t*d.z));
            }
        }
    }

    // ---- tampas: y = 0 (normal -y) e y = 1 (normal +y) ----
    if(std::fabs(d.y)>1e-12f){
        for(float yc : {0.f,1.f}){
            float t = (yc-o.y)/d.y;
            float x = o.x+t*d.x, z = o.z+t*d.z;
            if(x*x+z*z<=1.f)
                consider(t,Vector3(0.f,yc==0.f?-1.f:1.f,0.f));
        }
    }

    if(!found) return false;

    Vector3 p = o+d*best;
    hit.t      = best;
    hit.point  = p;
    hit.normal = bestN;
    if(bestN.y!=0.f){ hit.u = 0.5f+0.5f*p.x;                         hit.v = 0.5f+0.5f*p.z; }
    else            { hit.u = 0.5f+std::atan2(p.z,p.x)/(2.f*kPi);    hit.v = p.y; }
    return true;
}
