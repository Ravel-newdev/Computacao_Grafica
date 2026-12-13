#pragma once
#include <vector>
#include "Primitive.h"

/*
 * Malha de triangulos no espaco do objeto. Cada vertice tem (u,v) para textura.
 * A normal de cada triangulo e plana e aponta para o lado de onde o raio chega.
 *
 * Formas prontas (todas "base no chao e centradas em y", prontas para escalar):
 *   quad        quadrado 1x1 no plano y=0, x e z de 0 a 1, normal +y   (chao)
 *   box         cubo: x e z de -0.5 a 0.5, y de 0 a 1                  (casa, presentes)
 *   roof        prisma de telhado: base x,z em [-0.5,0.5], cumeeira em y=1 ao longo de z
 *   octahedron  octaedro centrado na origem, vertices a distancia 1    (estrela)
 */
class Mesh: public Primitive{
    struct Vertex{ Vector3 p; float u,v; };
    struct Tri   { int a,b,c; Vector3 n; };
    std::vector<Vertex> verts_;
    std::vector<Tri>    tris_;

protected:
    bool intersectLocal(const Vector3&,const Vector3&,float,float,HitRecord&)const override;
    void localBounds(Vector3& mn,Vector3& mx)const override;

public:
    explicit Mesh(const Material&);

    int  addVertex(const Vector3& p,float u=0.f,float v=0.f);
    void addTriangle(int a,int b,int c);     // ordem anti-horaria vista de fora

    // Face de 4 vertices (a,b,c,d em ordem de contorno) / triangulo, orientados
    // automaticamente para o lado de 'outward'. u,v: (0,0)(1,0)(1,1)(0,1).
    void addQuad(const Vector3& a,const Vector3& b,const Vector3& c,const Vector3& d,
                 const Vector3& outward);
    void addTri (const Vector3& a,const Vector3& b,const Vector3& c,const Vector3& outward);

    static Mesh quad      (const Material&);
    static Mesh box       (const Material&);
    static Mesh roof      (const Material&);
    static Mesh octahedron(const Material&);
};
