#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Camera.h"
#include "Object.h"
#include "Light.h"

// Vista pre-definida: uma camera completa (Eye, At, Up, d, janela, projecao)
// ligada a uma tecla (usada na demonstracao dos pontos de fuga, ortografica etc.)
struct View{
    char        key;
    std::string name;
    Camera      camera;
};

class Scene{
public:
    Camera camera;
    std::vector<View> views;
    Color  ambientLight{.1f,.1f,.1f};
    Color  background{.03f,.04f,.08f};
    std::vector<std::shared_ptr<Object>> objects;
    std::vector<Light> lights;
    bool ambientOn = true;                // tecla A liga/desliga a luz ambiente
    const Object* selected = nullptr;     // objeto escolhido pelo pick (realcado na imagem)
};
