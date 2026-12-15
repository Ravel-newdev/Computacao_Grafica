#pragma once
#include "Vector3.h"
#include "Matrix4.h"

/*
 * Quaternio q = w + x i + y j + z k, usado para rotacao em torno de um
 * eixo arbitrario (item 1.4.2 do enunciado).
 */
class Quaternion{
public:
    float w,x,y,z;

    Quaternion();                                        // identidade (1,0,0,0)
    Quaternion(float w,float x,float y,float z);

    // q = cos(a/2) + sin(a/2) * eixo_unitario     (angulo em graus)
    static Quaternion fromAxisAngle(const Vector3& axis,float degrees);
    // Menor rotacao que leva a direcao 'from' em 'to'
    static Quaternion fromTo(const Vector3& from,const Vector3& to);

    Quaternion operator*(const Quaternion&)const;        // produto de Hamilton
    Quaternion conjugate()const;
    Quaternion normalized()const;

    Vector3 rotate(const Vector3&)const;                 // q v q*
    Matrix4 toMatrix()const;                             // matriz 4x4 de rotacao
};
