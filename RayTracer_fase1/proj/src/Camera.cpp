#include "Camera.h"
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

Ray Camera::generateRay(int px,int py,int width,int height)const{
    // 1) centro do pixel na janela, em coordenadas de camera
    float xc = xmin_ + (px+.5f)/width *(xmax_-xmin_);
    float yc = ymax_ - (py+.5f)/height*(ymax_-ymin_);

    // 2) camera -> mundo pela base (u,v,w); o plano da janela esta em z_camera = -d
    Vector3 dir = u_*xc + v_*yc - w_*d_;

    // 3) raio a partir do olho
    return Ray(eye_,dir);
}
