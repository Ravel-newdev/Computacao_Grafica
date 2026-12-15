#include "Mesh.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

Mesh::Mesh(const Material& m):Primitive(m){}

int Mesh::addVertex(const Vector3& p,float u,float v){
    verts_.push_back({p,u,v});
    return static_cast<int>(verts_.size())-1;
}

void Mesh::addTriangle(int a,int b,int c){
    int n = static_cast<int>(verts_.size());
    if(a<0||b<0||c<0||a>=n||b>=n||c>=n)
        throw std::out_of_range("Mesh::addTriangle: indice de vertice invalido.");
    Vector3 nrm = (verts_[b].p-verts_[a].p).cross(verts_[c].p-verts_[a].p).normalized();
    tris_.push_back({a,b,c,nrm});
}

void Mesh::addQuad(const Vector3& a,const Vector3& b,const Vector3& c,const Vector3& d,
                   const Vector3& outward){
    int ia=addVertex(a,0,0), ib=addVertex(b,1,0), ic=addVertex(c,1,1), id=addVertex(d,0,1);
    Vector3 n = (b-a).cross(c-a);
    if(n.dot(outward)>=0.f){ addTriangle(ia,ib,ic); addTriangle(ia,ic,id); }
    else                   { addTriangle(ia,ic,ib); addTriangle(ia,id,ic); }
}

void Mesh::addTri(const Vector3& a,const Vector3& b,const Vector3& c,const Vector3& outward){
    int ia=addVertex(a,0,0), ib=addVertex(b,1,0), ic=addVertex(c,0.5f,1);
    Vector3 n = (b-a).cross(c-a);
    if(n.dot(outward)>=0.f) addTriangle(ia,ib,ic);
    else                    addTriangle(ia,ic,ib);
}

void Mesh::localBounds(Vector3& mn,Vector3& mx)const{
    if(verts_.empty()){ mn=mx=Vector3(); return; }
    mn=mx=verts_[0].p;
    for(const auto& v:verts_){
        mn = Vector3(std::min(mn.x,v.p.x),std::min(mn.y,v.p.y),std::min(mn.z,v.p.z));
        mx = Vector3(std::max(mx.x,v.p.x),std::max(mx.y,v.p.y),std::max(mx.z,v.p.z));
    }
}

bool Mesh::intersectLocal(const Vector3& o,const Vector3& d,float tMin,float tMax,HitRecord& hit)const{
    float best = tMax;
    const Tri* bestTri = nullptr;
    float bu=0.f, bv=0.f;

    for(const Tri& tr : tris_){
        // Moller-Trumbore (funciona com d sem normalizar)
        const Vector3& v0 = verts_[tr.a].p;
        Vector3 e1 = verts_[tr.b].p - v0;
        Vector3 e2 = verts_[tr.c].p - v0;
        Vector3 p  = d.cross(e2);
        float det  = e1.dot(p);
        if(std::fabs(det)<1e-12f) continue;               // raio paralelo ao triangulo
        float inv = 1.f/det;

        Vector3 tv = o - v0;
        float s = tv.dot(p)*inv;
        if(s<0.f || s>1.f) continue;

        Vector3 q = tv.cross(e1);
        float r = d.dot(q)*inv;
        if(r<0.f || s+r>1.f) continue;

        float t = e2.dot(q)*inv;
        if(t<tMin || t>best) continue;

        best=t; bestTri=&tr; bu=s; bv=r;
    }
    if(!bestTri) return false;

    const Vertex& A=verts_[bestTri->a];
    const Vertex& B=verts_[bestTri->b];
    const Vertex& C=verts_[bestTri->c];
    float w0 = 1.f-bu-bv;

    hit.t      = best;
    hit.point  = o+d*best;
    hit.normal = (bestTri->n.dot(d)>0.f) ? -bestTri->n : bestTri->n;   // de frente para o raio
    hit.u      = w0*A.u + bu*B.u + bv*C.u;
    hit.v      = w0*A.v + bu*B.v + bv*C.v;
    return true;
}

// ---------------------------------------------------------------------------
// Formas prontas
// ---------------------------------------------------------------------------

Mesh Mesh::quad(const Material& mat){
    Mesh m(mat);
    m.addQuad({0,0,0},{1,0,0},{1,0,1},{0,0,1},{0,1,0});    // u = x, v = z
    return m;
}

Mesh Mesh::box(const Material& mat){
    Mesh m(mat);
    const float x0=-.5f,x1=.5f, y0=0.f,y1=1.f, z0=-.5f,z1=.5f;
    m.addQuad({x1,y0,z0},{x1,y0,z1},{x1,y1,z1},{x1,y1,z0},{ 1,0,0});   // +x
    m.addQuad({x0,y0,z0},{x0,y0,z1},{x0,y1,z1},{x0,y1,z0},{-1,0,0});   // -x
    m.addQuad({x0,y1,z0},{x1,y1,z0},{x1,y1,z1},{x0,y1,z1},{0, 1,0});   // +y (topo)
    m.addQuad({x0,y0,z0},{x1,y0,z0},{x1,y0,z1},{x0,y0,z1},{0,-1,0});   // -y (base)
    m.addQuad({x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1},{0,0, 1});   // +z
    m.addQuad({x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0},{0,0,-1});   // -z
    return m;
}

Mesh Mesh::roof(const Material& mat){
    Mesh m(mat);
    Vector3 A(-.5f,0,-.5f), B(.5f,0,-.5f), C(.5f,0,.5f), D(-.5f,0,.5f);
    Vector3 R1(0,1,-.5f), R2(0,1,.5f);                                   // cumeeira
    m.addQuad(A,D,R2,R1,{-1,1,0});      // agua esquerda
    m.addQuad(B,C,R2,R1,{ 1,1,0});      // agua direita
    m.addTri (A,B,R1,{0,0,-1});         // oitao da frente
    m.addTri (D,C,R2,{0,0, 1});         // oitao de tras
    m.addQuad(A,B,C,D,{0,-1,0});        // fundo
    return m;
}

Mesh Mesh::octahedron(const Material& mat){
    Mesh m(mat);
    for(int i=0;i<8;++i){
        float sx=(i&1)?1.f:-1.f, sy=(i&2)?1.f:-1.f, sz=(i&4)?1.f:-1.f;
        m.addTri({sx,0,0},{0,sy,0},{0,0,sz},{sx,sy,sz});
    }
    return m;
}
