#pragma once

#include "Framebuffer.h"
#include "Renderer.h"
#include "Scene.h"

class Display
{
public:
    // Mostra uma imagem pronta (sem interacao).
    static void show(
        const Framebuffer& framebuffer,
        const char* title);

    // Janela interativa: renderiza a cena e renderiza de novo sempre que uma
    // tecla muda a camera.
    //
    //   + ou =        zoom in   (diminui a janela xmin..ymax)
    //   - ou _        zoom out  (aumenta a janela)
    //   0 ou P        volta a camera principal da cena
    //   S             salva o framebuffer atual como PNG na pasta screenshots/
    //   outras teclas vistas definidas na cena com "view" (1, 2, 3, O, B ...)
    //   Esc           fecha
    static void run(
        Scene& scene,
        Framebuffer& framebuffer,
        const Renderer& renderer,
        const char* title);
};
