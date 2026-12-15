#include "Camera.h"
#include <cmath>
#include <stdexcept>

Camera::Camera()
    : eye_(0,0,0),at_(0,0,-1),up_(0,1,0),
      d_(1.f),xmin_(-1.f),xmax_(1.f),ymin_(-1.f),ymax_(1.f)
{
    updateBasis();
}

Camera::Camera(const Vector3& eye,const Vector3& at,const Vector3& up,
               float d,float xmin,float xmax,float ymin,float ymax)
    : eye_(eye),at_(at),up_(up),
      d_(d),xmin_(xmin),xmax_(xmax),ymin_(ymin),ymax_(ymax)
{
    updateBasis();
}

void Camera::updateBasis(){
    Vector3 dir = eye_-at_;
    if(dir.length()<1e-6f)
        throw std::invalid_argument("Camera: Eye e At sao o mesmo ponto.");
    w_ = dir.normalized();

    Vector3 side = up_.cross(w_);
    if(side.length()<1e-6f)
        throw std::invalid_argument("Camera: Up paralelo a direcao de visada (Eye-At).");
    u_ = side.normalized();
    v_ = w_.cross(u_).normalized();
}

void Camera::setLookAt(const Vector3& eye,const Vector3& at,const Vector3& up){
    // So aplica se a nova base for valida; em caso de erro a camera continua como estava.
    Camera tmp = *this;
    tmp.eye_=eye; tmp.at_=at; tmp.up_=up;
    tmp.updateBasis();
    *this = tmp;
}

void Camera::setFocalDistance(float d){
    if(d<=0.f) throw std::invalid_argument("Camera: distancia focal d deve ser > 0.");
    d_ = d;
}

void Camera::setWindow(float xmin,float xmax,float ymin,float ymax){
    if(!(xmin<xmax) || !(ymin<ymax))
        throw std::invalid_argument("Camera: janela invalida (precisa xmin < xmax e ymin < ymax).");
    xmin_=xmin; xmax_=xmax; ymin_=ymin; ymax_=ymax;
}

void Camera::scaleWindow(float k){
    if(k<=0.f) throw std::invalid_argument("Camera: fator de zoom deve ser > 0.");
    float cx = .5f*(xmin_+xmax_), cy = .5f*(ymin_+ymax_);
    float hw = .5f*(xmax_-xmin_)*k, hh = .5f*(ymax_-ymin_)*k;
    xmin_=cx-hw; xmax_=cx+hw; ymin_=cy-hh; ymax_=cy+hh;
}

Vector3 Camera::getEye()const{return eye_;}
Vector3 Camera::getAt()const{return at_;}
Vector3 Camera::getUp()const{return up_;}
float   Camera::getFocalDistance()const{return d_;}
float   Camera::getXmin()const{return xmin_;}
float   Camera::getXmax()const{return xmax_;}
float   Camera::getYmin()const{return ymin_;}
float   Camera::getYmax()const{return ymax_;}

void Camera::setProjection(Projection p,float obliqueAngleDeg,float obliqueScale){
    if(obliqueScale<0.f) throw std::invalid_argument("Camera: escala da obliqua deve ser >= 0.");
    projection_    = p;
    obliqueAngle_  = obliqueAngleDeg;
    obliqueScale_  = obliqueScale;
}

const char* Camera::projectionName()const{
    switch(projection_){
        case Projection::Perspective:  return "perspectiva";
        case Projection::Orthographic: return "ortografica";
        case Projection::Oblique:      return "obliqua";
    }
    return "?";
}

Ray Camera::generateRay(int px,int py,int width,int height)const{
    // 1) centro do pixel na janela, em coordenadas de camera
    float xc = xmin_ + (px+.5f)/width *(xmax_-xmin_);
    float yc = ymax_ - (py+.5f)/height*(ymax_-ymin_);

    if(projection_==Projection::Perspective){
        // 2) camera -> mundo pela base (u,v,w); o plano da janela esta em z_camera = -d
        Vector3 dir = u_*xc + v_*yc - w_*d_;
        // 3) raio a partir do olho
        return Ray(eye_,dir);
    }

    // Projecoes paralelas: o raio nasce no plano que passa pelo olho (assim nada
    // entre o olho e a janela some) e a janela e ampliada por |Eye-At|/d.
    float   k      = (eye_-at_).length()/d_;
    Vector3 origin = eye_ + u_*(xc*k) + v_*(yc*k);

    if(projection_==Projection::Orthographic)
        return Ray(origin,-w_);

    constexpr float kPi = 3.14159265358979323846f;
    float   a     = obliqueAngle_*kPi/180.f;
    Vector3 slant = (u_*std::cos(a) + v_*std::sin(a))*obliqueScale_;
    // A profundidade e medida a partir do plano que passa por At: os pontos desse
    // plano ficam onde estariam na ortografica; os mais fundos deslizam na direcao
    // (cos a, sin a), os mais proximos no sentido contrario.
    origin = origin + slant*(eye_-at_).length();
    return Ray(origin,-w_-slant);
}
