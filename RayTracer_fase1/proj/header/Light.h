#pragma once
#include "Vector3.h"
#include "Color.h"

// Tipos de fonte luminosa (itens 1.5.1, 1.5.2 e 1.5.3 do enunciado).
enum class LightType{ Point, Spot, Directional };

class Light{
public:
    LightType type      = LightType::Point;
    Vector3   position  {0,0,0};    // pontual e spot
    Vector3   direction {0,-1,0};   // spot e direcional: para onde a luz APONTA (unitario)
    float     halfAngleDeg = 30.f;  // spot: meia-abertura do cone
    Color     intensity {1,1,1};
    bool      enabled   = true;     // permite ligar/desligar durante a apresentacao

    static Light point      (const Vector3& pos,const Color& c);
    static Light spot       (const Vector3& pos,const Vector3& dir,float halfAngleDeg,const Color& c);
    static Light directional(const Vector3& dir,const Color& c);

    const char* typeName() const;

    // Calcula, para o ponto p da superficie:
    //   L      direcao de p ate a luz (unitaria)
    //   dist   distancia ate a luz (infinita na direcional)
    //   factor fracao da luz que chega (1 = total; na spot cai a 0 na borda do cone)
    // Retorna false se a luz nao atinge p (fora do cone da spot).
    bool illuminate(const Vector3& p,Vector3& L,float& dist,float& factor) const;
};
