#pragma once
#include "Scene.h"
#include "Framebuffer.h"

class Renderer{
    float eps_=1e-4f;
    bool  closestHit(const Scene&,const Ray&,HitRecord&)const;
    bool  isInShadow(const Scene&,const Vector3& p,const Vector3& n,const Vector3& L,float dist)const;
    Color shade(const Scene&,const Ray&,const HitRecord&)const;
public:
    // Pick (item 5.1): lanca o raio do pixel (px,py) -- origem no canto SUPERIOR
    // esquerdo, como no Framebuffer -- e devolve o objeto mais proximo atingido.
    // width/height = tamanho da imagem. Retorna false se o raio nao acerta nada.
    bool pick(const Scene&,int px,int py,int width,int height,HitRecord&)const;
    void render(const Scene&,Framebuffer&)const;
};
