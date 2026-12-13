#pragma once
#include "Ray.h"

/*
 * Camera com os parametros do enunciado (itens 2.1 e 2.2):
 *
 *   Eye, At, Up        posicao, ponto visado e orientacao em torno do eixo de visada
 *   d                  distancia focal (distancia do olho ao plano da janela)
 *   xmin,xmax,ymin,ymax  janela, em coordenadas de CAMERA
 *
 * Base da camera:  w = (Eye-At)/|Eye-At|,  u = Up x w (normalizado),  v = w x u.
 * O olho olha para -w. O plano da janela fica em z_camera = -d.
 */
class Camera{
    Vector3 eye_,at_,up_,u_,v_,w_;
    float   d_;
    float   xmin_,xmax_,ymin_,ymax_;
    void    updateBasis();
public:
    Camera();
    Camera(const Vector3& eye,const Vector3& at,const Vector3& up,
           float d,float xmin,float xmax,float ymin,float ymax);

    // Edicao dos parametros (a base e recalculada quando necessario)
    void setLookAt(const Vector3& eye,const Vector3& at,const Vector3& up);
    void setFocalDistance(float d);
    void setWindow(float xmin,float xmax,float ymin,float ymax);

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
