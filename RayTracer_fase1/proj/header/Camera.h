#pragma once
#include "Ray.h"

// Tipo de projecao (item 3 do enunciado)
enum class Projection{
    Perspective,    // raios saem do olho                      (3.1)
    Orthographic,   // raios paralelos, perpendiculares a janela (3.2)
    Oblique         // raios paralelos, inclinados em relacao a janela (3.3)
};

/*
 * Camera com os parametros do enunciado (itens 2.1 e 2.2):
 *
 *   Eye, At, Up        posicao, ponto visado e orientacao em torno do eixo de visada
 *   d                  distancia focal (distancia do olho ao plano da janela)
 *   xmin,xmax,ymin,ymax  janela, em coordenadas de CAMERA
 *
 * Base da camera:  w = (Eye-At)/|Eye-At|,  u = Up x w (normalizado),  v = w x u.
 * O olho olha para -w. O plano da janela fica em z_camera = -d.
 *
 * Projecoes (a janela xmin..ymax vale para as tres):
 *   Perspectiva   raio = olho -> ponto da janela.
 *   Ortografica   raios paralelos a -w. Como a janela esta em unidades de
 *                 "plano a distancia d", ela e ampliada pelo fator |Eye-At|/d:
 *                 assim o enquadramento em torno do ponto At fica igual ao da
 *                 perspectiva e o zoom continua sendo so mudar a janela.
 *   Obliqua       raios paralelos com direcao  -w - l (cos a u + sin a v):
 *                 a = angulo das retas de profundidade na imagem, l = escala
 *                 da profundidade (l = 1 cavaleira, l = 0.5 cabinet).
 */
class Camera{
    Vector3 eye_,at_,up_,u_,v_,w_;
    float   d_;
    float   xmin_,xmax_,ymin_,ymax_;
    Projection projection_ = Projection::Perspective;
    float   obliqueAngle_ = 45.f;     // graus
    float   obliqueScale_ = 0.5f;
    void    updateBasis();
public:
    Camera();
    Camera(const Vector3& eye,const Vector3& at,const Vector3& up,
           float d,float xmin,float xmax,float ymin,float ymax);

    // Edicao dos parametros (a base e recalculada quando necessario)
    void setLookAt(const Vector3& eye,const Vector3& at,const Vector3& up);
    void setFocalDistance(float d);
    void setWindow(float xmin,float xmax,float ymin,float ymax);

    // Tipo de projecao. angle e scale so valem para Oblique.
    void setProjection(Projection p,float obliqueAngleDeg=45.f,float obliqueScale=0.5f);
    Projection projection()const{return projection_;}
    float obliqueAngle()const{return obliqueAngle_;}
    float obliqueScale()const{return obliqueScale_;}
    const char* projectionName()const;

    // Zoom pela janela: k > 1 aumenta o campo de visao (zoom out),
    // k < 1 diminui (zoom in). A janela escala em torno do seu centro.
    void scaleWindow(float k);

    Vector3 getEye()const;
    Vector3 getAt()const;
    Vector3 getUp()const;
    float   getFocalDistance()const;
    float   getXmin()const;
    float   getXmax()const;
    float   getYmin()const;
    float   getYmax()const;

    // Raio primario pelo centro do pixel (px,py), imagem width x height.
    // py = 0 e a linha de cima da imagem.
    Ray generateRay(int px,int py,int width,int height)const;
};
