
#include <iostream>
#include <exception>
#include <filesystem>

#include "SceneLoader.h"
#include "Framebuffer.h"
#include "Renderer.h"
#include "Display.h"


namespace fs = std::filesystem;


static fs::path getDefaultScenePath()
{
    /*
     * O CMake define SCENES_DIR com o caminho absoluto da pasta
     * scenes/ do projeto (ver CMakeLists.txt). Assim o executavel
     * funciona em Windows, Linux e Mac sem depender de __FILE__.
     */

#ifdef SCENES_DIR
    return fs::path(SCENES_DIR) / "natal.txt";
#else
    return fs::path("scenes") / "natal.txt";
#endif
}


int main(int argc, char* argv[])
{
    try
    {
        // -----------------------------------------------------
        // Resolução da imagem
        // -----------------------------------------------------

        constexpr int WIDTH  = 500;
        constexpr int HEIGHT = 500;


        // -----------------------------------------------------
        // Arquivo da cena
        // -----------------------------------------------------

        fs::path sceneFile;


        if (argc > 1)
        {
            /*
             * Permite passar outro arquivo na linha de comando:
             *
             *     raytracer.exe scenes\\outra_cena.txt
             */

            sceneFile = fs::path(argv[1]);
        }
        else
        {
            sceneFile = getDefaultScenePath();
        }


        // -----------------------------------------------------
        // Verifica arquivo
        // -----------------------------------------------------

        if (!fs::exists(sceneFile))
        {
            std::cerr
                << "\nScene file not found:\n"
                << sceneFile
                << "\n";

            return 1;
        }


        std::cout
            << "\nLoading scene:\n"
            << sceneFile
            << "\n\n";


        // -----------------------------------------------------
        // Lê a cena
        // -----------------------------------------------------

        Scene scene = SceneLoader::loadFromFile(sceneFile.string());


        // -----------------------------------------------------
        // Cria framebuffer
        // -----------------------------------------------------

        Framebuffer framebuffer(WIDTH,HEIGHT);


        // -----------------------------------------------------
        // Ray Tracing + janela interativa
        //
        // Display::run renderiza a cena e renderiza de novo quando
        // uma tecla muda a camera (zoom, vistas, projecoes).
        // OpenGL apenas mostra os pixels.
        // -----------------------------------------------------

        Renderer renderer;

        std::cout
            << "Rendering "
            << WIDTH
            << " x "
            << HEIGHT
            << " pixels...\n";

        Display::run( scene, framebuffer, renderer, "CPU Ray Tracer");
    }

    catch (
        const std::exception& e
    )
    {
        std::cerr
            << "\nERROR: "
            << e.what()
            << "\n";

        return 1;
    }


    return 0;
}
