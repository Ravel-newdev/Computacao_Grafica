#include "Light.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace{
    constexpr float kPi = 3.14159265358979f;

    Vector3 unitDirection(const Vector3& d,const char* ctx){
        if(d.length()<1e-6f)
            throw std::runtime_error(std::string("Direcao nula na luz ")+ctx);
        return d.normalized();
    }
}

Light Light::point(const Vector3& pos,const Color& c){
    Light l; l.type=LightType::Point; l.position=pos; l.intensity=c;
    return l;
}

Light Light::spot(const Vector3& pos,const Vector3& dir,float halfAngleDeg,const Color& c){
    if(halfAngleDeg<=0.f || halfAngleDeg>=90.f)
        throw std::runtime_error("Meia-abertura da spot deve estar entre 0 e 90 graus");
    Light l; l.type=LightType::Spot; l.position=pos;
    l.direction=unitDirection(dir,"spot");
    l.halfAngleDeg=halfAngleDeg; l.intensity=c;
    return l;
}

Light Light::directional(const Vector3& dir,const Color& c){
    Light l; l.type=LightType::Directional;
    l.direction=unitDirection(dir,"directional");
    l.intensity=c;
    return l;
}

const char* Light::typeName() const{
    switch(type){
        case LightType::Point:       return "pontual";
        case LightType::Spot:        return "spot";
        case LightType::Directional: return "direcional";
    }
    return "?";
}

bool Light::illuminate(const Vector3& p,Vector3& L,float& dist,float& factor) const{
    factor=1.f;
    if(type==LightType::Directional){
        L    = (direction*-1.f).normalized();
        dist = std::numeric_limits<float>::infinity();
        return true;
    }
    Vector3 d = position-p;
    dist = d.length();
    if(dist<1e-6f) return false;
    L = d/dist;

    if(type==LightType::Spot){
        // angulo entre o eixo do spot e a direcao da luz ate o ponto
        float cosA     = (L*-1.f).dot(direction);
        float cosOuter = std::cos(halfAngleDeg*kPi/180.f);
        float cosInner = std::cos(0.7f*halfAngleDeg*kPi/180.f);  // miolo com intensidade total
        if(cosA<=cosOuter) return false;
        float t = std::min(1.f,(cosA-cosOuter)/(cosInner-cosOuter));
        factor  = t*t*(3.f-2.f*t);                               // smoothstep: borda suave
    }
    return true;
}
