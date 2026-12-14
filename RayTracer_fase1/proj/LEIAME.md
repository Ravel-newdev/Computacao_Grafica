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

## Projecoes e vistas (Fase 4)

Tipo de projecao da camera (vale para `camera` e para cada `view`):

    projection perspective
    projection orthographic
    projection oblique ANGULO ESCALA      # ex.: projection oblique 45 0.5 (cabinet)

Na ortografica e na obliqua os raios sao paralelos e a janela e ampliada por
|Eye-At|/d, para o enquadramento em torno de At ficar igual ao da perspectiva.

Vistas ligadas a teclas (a vista comeca como copia da camera principal):

    view 1 um_ponto_de_fuga
        camera ex ey ez  ax ay az  ux uy uz  d
        janela xmin xmax ymin ymax
        projection perspective
    endview

## Teclas da janela

    + ou =    zoom in   (diminui a janela)
    - ou _    zoom out  (aumenta a janela)
    0 ou P    camera principal
    1 2 3     um, dois e tres pontos de fuga
    O         ortografica
    B         obliqua
    Esc       fecha
