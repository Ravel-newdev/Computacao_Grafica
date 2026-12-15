#include "Matrix4.h"
#include "Quaternion.h"
#include <cmath>
#include <stdexcept>

namespace{
    constexpr float kDegToRad = 3.14159265358979323846f/180.f;
}

Matrix4::Matrix4(){
    for(int i=0;i<4;++i)
        for(int j=0;j<4;++j)
            m[i][j] = (i==j) ? 1.f : 0.f;
}

Matrix4 Matrix4::identity(){return Matrix4();}

Matrix4 Matrix4::translation(float x,float y,float z){
    Matrix4 r;
    r.m[0][3]=x; r.m[1][3]=y; r.m[2][3]=z;
    return r;
}

Matrix4 Matrix4::scale(float sx,float sy,float sz){
    Matrix4 r;
    r.m[0][0]=sx; r.m[1][1]=sy; r.m[2][2]=sz;
    return r;
}

Matrix4 Matrix4::rotationX(float deg){
    float c=std::cos(deg*kDegToRad), s=std::sin(deg*kDegToRad);
    Matrix4 r;
    r.m[1][1]= c; r.m[1][2]=-s;
    r.m[2][1]= s; r.m[2][2]= c;
    return r;
}

Matrix4 Matrix4::rotationY(float deg){
    float c=std::cos(deg*kDegToRad), s=std::sin(deg*kDegToRad);
    Matrix4 r;
    r.m[0][0]= c; r.m[0][2]= s;
    r.m[2][0]=-s; r.m[2][2]= c;
    return r;
}

Matrix4 Matrix4::rotationZ(float deg){
    float c=std::cos(deg*kDegToRad), s=std::sin(deg*kDegToRad);
    Matrix4 r;
    r.m[0][0]= c; r.m[0][1]=-s;
    r.m[1][0]= s; r.m[1][1]= c;
    return r;
}

Matrix4 Matrix4::rotationAxis(const Vector3& axis,float deg){
    return Quaternion::fromAxisAngle(axis,deg).toMatrix();
}

Matrix4 Matrix4::rotationAxisAt(const Vector3& p,const Vector3& axis,float deg){
    return translation(p.x,p.y,p.z) * rotationAxis(axis,deg) * translation(-p.x,-p.y,-p.z);
}

Matrix4 Matrix4::rotationFromTo(const Vector3& from,const Vector3& to){
    return Quaternion::fromTo(from,to).toMatrix();
}

Matrix4 Matrix4::shear(float xy,float xz,float yx,float yz,float zx,float zy){
    Matrix4 r;
    r.m[0][1]=xy; r.m[0][2]=xz;
    r.m[1][0]=yx; r.m[1][2]=yz;
    r.m[2][0]=zx; r.m[2][1]=zy;
    return r;
}

Matrix4 Matrix4::reflection(const Vector3& P,const Vector3& normal){
    Vector3 n = normal.normalized();
    if(n.length()<0.5f)
        throw std::invalid_argument("Matrix4::reflection: normal do plano nula.");
    float nv[3] = {n.x,n.y,n.z};
    float pn = P.dot(n);
    Matrix4 r;
    // x' = x - 2((x-P).n) n  =  (I - 2 n n^T) x + 2 (P.n) n
    for(int i=0;i<3;++i){
        for(int j=0;j<3;++j)
            r.m[i][j] = (i==j ? 1.f : 0.f) - 2.f*nv[i]*nv[j];
        r.m[i][3] = 2.f*pn*nv[i];
    }
    return r;
}

Matrix4 Matrix4::operator*(const Matrix4& o)const{
    Matrix4 r;
    for(int i=0;i<4;++i)
        for(int j=0;j<4;++j){
            float s=0.f;
            for(int k=0;k<4;++k) s += m[i][k]*o.m[k][j];
            r.m[i][j]=s;
        }
    return r;
}

Matrix4 Matrix4::transposed()const{
    Matrix4 r;
    for(int i=0;i<4;++i)
        for(int j=0;j<4;++j)
            r.m[i][j]=m[j][i];
    return r;
}

Matrix4 Matrix4::inverse()const{
    // Gauss-Jordan com pivoteamento parcial, em double
    double a[4][8];
    for(int i=0;i<4;++i)
        for(int j=0;j<4;++j){
            a[i][j]   = m[i][j];
            a[i][4+j] = (i==j) ? 1.0 : 0.0;
        }

    for(int col=0;col<4;++col){
        int piv=col;
        for(int r=col+1;r<4;++r)
            if(std::fabs(a[r][col])>std::fabs(a[piv][col])) piv=r;
        if(std::fabs(a[piv][col])<1e-12)
            throw std::runtime_error("Matrix4: matriz singular (alguma escala igual a 0?).");
        if(piv!=col)
            for(int j=0;j<8;++j) std::swap(a[piv][j],a[col][j]);

        double d=a[col][col];
        for(int j=0;j<8;++j) a[col][j]/=d;

        for(int r=0;r<4;++r){
            if(r==col) continue;
            double f=a[r][col];
            if(f==0.0) continue;
            for(int j=0;j<8;++j) a[r][j]-=f*a[col][j];
        }
    }

    Matrix4 r;
    for(int i=0;i<4;++i)
        for(int j=0;j<4;++j)
            r.m[i][j]=static_cast<float>(a[i][4+j]);
    return r;
}

float Matrix4::linearDeterminant()const{
    return m[0][0]*(m[1][1]*m[2][2]-m[1][2]*m[2][1])
         - m[0][1]*(m[1][0]*m[2][2]-m[1][2]*m[2][0])
         + m[0][2]*(m[1][0]*m[2][1]-m[1][1]*m[2][0]);
}

Vector3 Matrix4::transformPoint(const Vector3& p)const{
    return {
        m[0][0]*p.x+m[0][1]*p.y+m[0][2]*p.z+m[0][3],
        m[1][0]*p.x+m[1][1]*p.y+m[1][2]*p.z+m[1][3],
        m[2][0]*p.x+m[2][1]*p.y+m[2][2]*p.z+m[2][3]
    };
}

Vector3 Matrix4::transformVector(const Vector3& v)const{
    return {
        m[0][0]*v.x+m[0][1]*v.y+m[0][2]*v.z,
        m[1][0]*v.x+m[1][1]*v.y+m[1][2]*v.z,
        m[2][0]*v.x+m[2][1]*v.y+m[2][2]*v.z
    };
}
