#include "Primitive.h"
#include <algorithm>
#include <limits>

Primitive::Primitive(const Material& m):material_(m){}

void Primitive::setTransform(const Matrix4& model){
    Matrix4 inv = model.inverse();          // pode lancar excecao: nada e alterado
    model_            = model;
    inverse_          = inv;
    inverseTranspose_ = inv.transposed();
}

bool Primitive::intersect(const Ray& ray,float tMin,float tMax,HitRecord& hit)const{
    Vector3 o = inverse_.transformPoint (ray.origin);
    Vector3 d = inverse_.transformVector(ray.direction);   // sem normalizar

    HitRecord local;
    if(!intersectLocal(o,d,tMin,tMax,local)) return false;

    hit.t        = local.t;
    hit.point    = ray.at(local.t);
    // Normal: n' = (M^-1)^T n. Vale tambem para espelho (det < 0): a normal
    // externa continua externa, porque ela e calculada no espaco do objeto.
    hit.normal   = inverseTranspose_.transformVector(local.normal).normalized();
    hit.u        = local.u;
    hit.v        = local.v;
    hit.material = &material_;
    hit.object   = this;
    return true;
}

void Primitive::worldBounds(Vector3& mn,Vector3& mx)const{
    Vector3 lo,hi;
    localBounds(lo,hi);

    const float inf = std::numeric_limits<float>::infinity();
    mn = Vector3( inf, inf, inf);
    mx = Vector3(-inf,-inf,-inf);

    for(int i=0;i<8;++i){
        Vector3 c((i&1)?hi.x:lo.x, (i&2)?hi.y:lo.y, (i&4)?hi.z:lo.z);
        Vector3 w = model_.transformPoint(c);
        mn = Vector3(std::min(mn.x,w.x),std::min(mn.y,w.y),std::min(mn.z,w.z));
        mx = Vector3(std::max(mx.x,w.x),std::max(mx.y,w.y),std::max(mx.z,w.z));
    }
}
