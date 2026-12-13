#pragma once
#include "Vector3.h"

/*
 * Matriz 4x4 (linha por coluna) para transformacoes AFINS em coordenadas
 * homogeneas. Ponto = (x,y,z,1), vetor/direcao = (x,y,z,0).
 *
 * Composicao: (A * B) aplica B primeiro e depois A.
 * Angulos em GRAUS, sentido anti-horario olhando da ponta do eixo para a origem.
 */
class Matrix4{
public:
    float m[4][4];

    Matrix4();                                   // identidade

    // ---- fabricas ------------------------------------------------------
    static Matrix4 identity();
    static Matrix4 translation(float x,float y,float z);
    static Matrix4 scale(float sx,float sy,float sz);

    static Matrix4 rotationX(float degrees);
    static Matrix4 rotationY(float degrees);
    static Matrix4 rotationZ(float degrees);

    // Rotacao em torno de um eixo arbitrario (por quaternio)
    static Matrix4 rotationAxis(const Vector3& axis,float degrees);
    // Idem, com o eixo passando por 'point'
    static Matrix4 rotationAxisAt(const Vector3& point,const Vector3& axis,float degrees);
    // Menor rotacao que leva a direcao 'from' na direcao 'to' (por quaternio)
    static Matrix4 rotationFromTo(const Vector3& from,const Vector3& to);

    // Cisalhamento: a 1a letra e a coordenada que muda, a 2a e de quem ela depende.
    //   x' = x + xy*y + xz*z
    //   y' = yx*x + y + yz*z
    //   z' = zx*x + zy*y + z
    static Matrix4 shear(float xy,float xz,float yx,float yz,float zx,float zy);

    // Espelho em relacao ao plano que passa por 'pointOnPlane' com normal 'normal'
    static Matrix4 reflection(const Vector3& pointOnPlane,const Vector3& normal);

    // ---- operacoes -----------------------------------------------------
    Matrix4 operator*(const Matrix4&)const;
    Matrix4 transposed()const;
    Matrix4 inverse()const;                      // lanca std::runtime_error se singular
    float   linearDeterminant()const;            // det da parte 3x3 (negativo => espelho)

    Vector3 transformPoint (const Vector3&)const;   // w = 1 (usa a translacao)
    Vector3 transformVector(const Vector3&)const;   // w = 0 (ignora a translacao)
};
