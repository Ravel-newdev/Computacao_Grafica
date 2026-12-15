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

## Luzes e sombra (Fase 5)

    light point       x y z   r g b                       pontual
    light spot        x y z   dx dy dz  meia_abertura  r g b
    light directional dx dy dz   r g b                    d = para onde a luz aponta
    light x y z r g b                                     formato antigo = pontual

- **Spot:** a luz so atinge pontos dentro do cone (meia-abertura em graus); o miolo
  (70% do angulo) tem intensidade total e a borda cai suavemente a zero.
- **Direcional:** nao tem posicao; o raio de sombra vai ate o infinito.
- **Sombra:** cada luz lanca o seu proprio raio de sombra (pontual/spot ate a luz,
  direcional ate o infinito). Face de costas para a luz nao e iluminada.
- As luzes sao numeradas na ordem em que aparecem no arquivo da cena.

## Pick (Fase 6)

Clique com o botao esquerdo em qualquer ponto da imagem: o programa lanca o raio
daquele pixel (o mesmo da renderizacao, com a camera, a projecao e o zoom atuais)
e seleciona o objeto mais proximo atingido. O objeto fica realcado em amarelo, o
titulo da janela mostra o nome e o terminal imprime nome, tipo, material, ponto
de impacto e distancia. Clicar no fundo limpa a selecao.

- O GLFW entrega o cursor com a origem no canto SUPERIOR esquerdo, a mesma do
  `Framebuffer`; nao se inverte o y (no GLUT do professor era `y = altura - y`).
- A posicao e convertida proporcionalmente (janela -> imagem), entao funciona
  mesmo se a janela tiver tamanho diferente da imagem.
- Codigo: `Renderer::pick` e `onMouseButton` em `Display.cpp`.

## Teclas da janela

    + ou =    zoom in   (diminui a janela)
    - ou _    zoom out  (aumenta a janela)
    0 ou P    camera principal
    1 2 3     um, dois e tres pontos de fuga
    O         ortografica
    B         obliqua
    A         liga/desliga a luz ambiente
    Q W E R T Y U I   liga/desliga as luzes 1 a 8 (na ordem do arquivo)
    clique    pick (seleciona o objeto sob o mouse)
    Esc       fecha
