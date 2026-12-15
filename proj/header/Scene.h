#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Camera.h"
#include "Object.h"
#include "Light.h"
#include "Texture.h"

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
    // Guarda as texturas, os materiaisa guardam so ponteiros para elas.
    // shared_ptr mantem o endereco fixo mesmo se a Scene for copiada/movida.
    std::vector<std::shared_ptr<Texture>> textures;
    bool ambientOn = true;                // tecla A liga/desliga a luz ambiente
    const Object* selected = nullptr;     // objeto escolhido pelo pick (realcado na imagem)
};
