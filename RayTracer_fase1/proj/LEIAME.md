# Ray Tracer - Computação Gráfica I

## Compilar no Windows (Visual Studio 2022 ou Build Tools + CMake)

Abra o "Developer PowerShell for VS" na pasta do projeto:

    cmake -S . -B build
    cmake --build build --config Release
    .\build\Release\raytracer.exe

Para outra cena: `.\build\Release\raytracer.exe scenes\outra.txt`

Requisitos: CMake 3.16+, compilador C++17 e Git (o CMake baixa o GLFW sozinho
na primeira configuração). Esc fecha a janela.

## Estrutura

    src/      código .cpp
    header/   cabeçalhos .h
    scenes/   cenas em texto

## Formato da câmera nas cenas (Fase 1)

    camera
    ex ey ez        # Eye
    ax ay az        # At
    ux uy uz        # Up
    d               # distância focal
    janela
    xmin xmax ymin ymax   # em coordenadas de câmera

A janela deve ter a mesma proporção da imagem (500 x 500 -> janela quadrada),
senão os pixels ficam retangulares.
