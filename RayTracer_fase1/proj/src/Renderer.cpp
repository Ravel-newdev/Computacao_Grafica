#include "Renderer.h"
#include <limits>
#include <cmath>
#include <iostream>


bool Renderer::closestHit(const Scene&s,const Ray&r,HitRecord&hit)const{
    // STUDENT TODO 3: escolher a intersecao mais proxima.
    bool  found   = false;
    float closest = std::numeric_limits<float>::infinity();
    
    for(const auto&o:s.objects){
        HitRecord h;
        if(o->intersect(r,eps_,closest,h)){
            found   = true;
            closest = h.t;
            hit     = h;
        }
    }
    return found;
}

bool Renderer::isInShadow(const Scene&s,const Vector3&p,const Vector3&n,const Vector3&L,float dist)const{
    // Raio de sombra do ponto ate a luz. Na luz direcional dist e infinito:
    // qualquer objeto na direcao -direction faz sombra.
    Ray   sr(p+n*eps_,L);
    float tMax = std::isinf(dist) ? dist : dist-eps_;

    for (const auto&o:s.objects){
        HitRecord h;
        if(o->intersect(sr,eps_,tMax,h)) return true;
    }
    return false;
}

Color Renderer::shade(const Scene&s, const Ray& r, const HitRecord& h)const{
    // Modelo de Phong: ambiente + (difusa + especular) de cada luz que nao esta na sombra.
    const Material&m = *h.material;

    // Textura: a cor da imagem em (u,v) substitui o kd. o ka passa a ser
    // uma fracao dessa cor (sombra fica da cor da textura, so mais escura)
    Color kd = m.kd, ka = m.ka;
    if(m.texture && !m.texture->empty()){
        kd = m.texture->sample(h.u*m.repeatU,h.v*m.repeatV);
        ka = m.ka*kd;
    }

    Color out        = s.ambientOn ? ka*s.ambientLight : Color(0,0,0);
    Vector3 N        = h.normal.normalized();
    Vector3 V        = (-r.direction).normalized();

    for (const auto&l:s.lights){
        if(!l.enabled) continue;

        Vector3 L; float dist, factor;
        if(!l.illuminate(h.point,L,dist,factor)) continue;   // fora do cone da spot

        float ndotl = N.dot(L);
        if(ndotl<=0.f) continue;                             // face de costas para a luz
        if(isInShadow(s,h.point,N,L,dist)) continue;

        Color   I    = l.intensity*factor;
        Color   diff = (kd*I)*ndotl;
        Vector3 R    = (2.f*ndotl*N - L).normalized();
        float   rv   = std::max(0.f,R.dot(V));
        Color   spec = (m.ks*I)*std::pow(rv,m.shininess);
        out         += diff + spec;
    }
    // Objeto escolhido no pick: realce amarelado
    if(h.object!=nullptr && h.object==s.selected)
        out = out*0.55f + Color(0.45f,0.38f,0.02f);
    return out.clamped();
}

bool Renderer::pick(const Scene&s,int px,int py,int width,int height,HitRecord&hit)const{
    if(px<0||py<0||px>=width||py>=height) return false;
    Ray r = s.camera.generateRay(px,py,width,height);   // mesmo raio da renderizacao
    return closestHit(s,r,hit);
}
void Renderer::render(const Scene&s,Framebuffer&fb)const{
    #pragma omp parallel for schedule(dynamic)  // separa as iterações do for (cada linha) em threads
    for (int y=0; y<fb.height(); ++y){
        for (int x=0; x<fb.width(); ++x){
            Ray r = s.camera.generateRay(x,y,fb.width(),fb.height());

            HitRecord h;
            fb.setPixel(x,y,closestHit(s,r,h)?shade(s,r,h):s.background);
        }
    }
}
