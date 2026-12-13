#include "Quaternion.h"
#include <cmath>
#include <stdexcept>

namespace{
    constexpr float kDegToRad = 3.14159265358979323846f/180.f;
}

Quaternion::Quaternion():w(1),x(0),y(0),z(0){}
Quaternion::Quaternion(float W,float X,float Y,float Z):w(W),x(X),y(Y),z(Z){}

Quaternion Quaternion::fromAxisAngle(const Vector3& axis,float degrees){
    Vector3 a = axis.normalized();
    if(a.length()<0.5f)
        throw std::invalid_argument("Quaternion: eixo de rotacao nulo.");
    float half = 0.5f*degrees*kDegToRad;
    float s = std::sin(half);
    return Quaternion(std::cos(half), a.x*s, a.y*s, a.z*s);
}

Quaternion Quaternion::fromTo(const Vector3& from,const Vector3& to){
    Vector3 a = from.normalized(), b = to.normalized();
    if(a.length()<0.5f || b.length()<0.5f)
        throw std::invalid_argument("Quaternion::fromTo: direcao nula.");

    float d = a.dot(b);
    if(d>0.999999f) return Quaternion();                 // ja alinhados

    if(d<-0.999999f){                                    // opostos: 180 graus
        Vector3 perp = a.cross(Vector3(1,0,0));
        if(perp.length()<1e-3f) perp = a.cross(Vector3(0,1,0));
        perp = perp.normalized();
        return Quaternion(0,perp.x,perp.y,perp.z);
    }
    Vector3 c = a.cross(b);
    return Quaternion(1.f+d,c.x,c.y,c.z).normalized();
}

Quaternion Quaternion::operator*(const Quaternion& o)const{
    return Quaternion(
        w*o.w - x*o.x - y*o.y - z*o.z,
        w*o.x + x*o.w + y*o.z - z*o.y,
        w*o.y - x*o.z + y*o.w + z*o.x,
        w*o.z + x*o.y - y*o.x + z*o.w);
}

Quaternion Quaternion::conjugate()const{return Quaternion(w,-x,-y,-z);}

Quaternion Quaternion::normalized()const{
    float n = std::sqrt(w*w+x*x+y*y+z*z);
    if(n<1e-12f) return Quaternion();
    return Quaternion(w/n,x/n,y/n,z/n);
}

Vector3 Quaternion::rotate(const Vector3& v)const{
    Vector3 q(x,y,z);
    Vector3 t = 2.f*q.cross(v);
    return v + w*t + q.cross(t);
}

Matrix4 Quaternion::toMatrix()const{
    Quaternion q = normalized();
    float xx=q.x*q.x, yy=q.y*q.y, zz=q.z*q.z;
    float xy=q.x*q.y, xz=q.x*q.z, yz=q.y*q.z;
    float wx=q.w*q.x, wy=q.w*q.y, wz=q.w*q.z;

    Matrix4 r;
    r.m[0][0]=1.f-2.f*(yy+zz); r.m[0][1]=2.f*(xy-wz);     r.m[0][2]=2.f*(xz+wy);
    r.m[1][0]=2.f*(xy+wz);     r.m[1][1]=1.f-2.f*(xx+zz); r.m[1][2]=2.f*(yz-wx);
    r.m[2][0]=2.f*(xz-wy);     r.m[2][1]=2.f*(yz+wx);     r.m[2][2]=1.f-2.f*(xx+yy);
    return r;
}
