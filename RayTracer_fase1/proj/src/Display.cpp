#define GL_SILENCE_DEPRECATION

#include "Display.h"

#include <GLFW/glfw3.h>

#include <cctype>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>


namespace
{
    // ---------------------------------------------------------
    // Cria a janela e prepara o OpenGL (so para mostrar pixels)
    // ---------------------------------------------------------

    GLFWwindow* createWindow(const Framebuffer& framebuffer, const char* title)
    {
        if (!glfwInit())
        {
            throw std::runtime_error("Could not initialize GLFW.");
        }

        // IMPORTANTE PARA macOS: nao solicitar OpenGL Core Profile.
        // Deixamos GLFW criar um contexto OpenGL legado, necessario
        // para glDrawPixels().
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

        GLFWwindow* window = glfwCreateWindow(framebuffer.width(),
                                              framebuffer.height(),
                                              title,
                                              nullptr,
                                              nullptr);

        if (window == nullptr)
        {
            glfwTerminate();
            throw std::runtime_error("Could not create GLFW window.");
        }

        glfwMakeContextCurrent(window);

        // Sincroniza atualizacao com monitor
        glfwSwapInterval(1);

        glViewport(0, 0, framebuffer.width(), framebuffer.height());

        // Nao usamos iluminacao, depth buffer, shaders nem texturas do OpenGL.
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_LIGHTING);

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

        // Coordenadas da janela = coordenadas do framebuffer:
        // (0,0) no canto superior esquerdo.
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0.0, framebuffer.width(), framebuffer.height(), 0.0, -1.0, 1.0);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        return window;
    }


    // ---------------------------------------------------------
    // Desenha o framebuffer na janela
    // ---------------------------------------------------------

    void drawFrame(GLFWwindow* window, const Framebuffer& framebuffer)
    {
        int windowFramebufferWidth;
        int windowFramebufferHeight;

        glfwGetFramebufferSize(window,
                               &windowFramebufferWidth,
                               &windowFramebufferHeight);

        glViewport(0, 0, windowFramebufferWidth, windowFramebufferHeight);

        glClear(GL_COLOR_BUFFER_BIT);

        // Razao entre framebuffer Retina e imagem do ray tracer
        float scaleX = static_cast<float>(windowFramebufferWidth)
                     / static_cast<float>(framebuffer.width());

        float scaleY = static_cast<float>(windowFramebufferHeight)
                     / static_cast<float>(framebuffer.height());

        // Posicao inicial no canto superior esquerdo
        glRasterPos2i(0, 0);

        // Amplia a imagem e inverte verticalmente
        glPixelZoom(scaleX, -scaleY);

        glDrawPixels(framebuffer.width(),
                     framebuffer.height(),
                     GL_RGB,
                     GL_UNSIGNED_BYTE,
                     framebuffer.data());

        glPixelZoom(1.0f, 1.0f);

        glfwSwapBuffers(window);
    }


    // ---------------------------------------------------------
    // Estado da janela interativa
    // ---------------------------------------------------------

    struct InteractiveState
    {
        Scene*          scene    = nullptr;
        Framebuffer*    fb       = nullptr;
        const Renderer* renderer = nullptr;
        Camera          initial;            // camera principal (tecla 0 ou P)
        std::string     viewName = "principal";
        bool            dirty    = true;    // precisa renderizar de novo
    };

    constexpr float kZoomStep = 0.8f;       // + : janela x 0.8   - : janela / 0.8

    std::string describe(const InteractiveState& st)
    {
        const Camera& c = st.scene->camera;
        std::ostringstream o;
        o << st.viewName << " | " << c.projectionName()
          << " | Eye(" << c.getEye().x << ", " << c.getEye().y << ", " << c.getEye().z << ")"
          << " At("    << c.getAt().x  << ", " << c.getAt().y  << ", " << c.getAt().z  << ")"
          << " Up("    << c.getUp().x  << ", " << c.getUp().y  << ", " << c.getUp().z  << ")"
          << " d=" << c.getFocalDistance()
          << " janela[" << c.getXmin() << ", " << c.getXmax() << "] x ["
                        << c.getYmin() << ", " << c.getYmax() << "]";
        if (c.projection() == Projection::Oblique)
            o << " obliqua(angulo=" << c.obliqueAngle() << ", escala=" << c.obliqueScale() << ")";
        return o.str();
    }

    void onChar(GLFWwindow* window, unsigned int codepoint)
    {
        auto* st = static_cast<InteractiveState*>(glfwGetWindowUserPointer(window));
        if (st == nullptr || codepoint > 127) return;

        char key = static_cast<char>(std::tolower(static_cast<int>(codepoint)));

        if (key == '+' || key == '=')
        {
            st->scene->camera.scaleWindow(kZoomStep);
            st->dirty = true;
        }
        else if (key == '-' || key == '_')
        {
            st->scene->camera.scaleWindow(1.0f / kZoomStep);
            st->dirty = true;
        }
        else if (key == '0' || key == 'p')
        {
            st->scene->camera = st->initial;
            st->viewName      = "principal";
            st->dirty         = true;
        }
        else
        {
            for (const View& v : st->scene->views)
            {
                if (v.key == key)
                {
                    st->scene->camera = v.camera;
                    st->viewName      = v.name;
                    st->dirty         = true;
                    break;
                }
            }
        }
    }
}


void Display::show(const Framebuffer& framebuffer, const char* title)
{
    GLFWwindow* window = createWindow(framebuffer, title);

    while (!glfwWindowShouldClose(window))
    {
        drawFrame(window, framebuffer);
        glfwPollEvents();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
    }

    glfwDestroyWindow(window);
    glfwTerminate();
}


void Display::run(Scene& scene,
                  Framebuffer& framebuffer,
                  const Renderer& renderer,
                  const char* title)
{
    GLFWwindow* window = createWindow(framebuffer, title);

    InteractiveState state;
    state.scene    = &scene;
    state.fb       = &framebuffer;
    state.renderer = &renderer;
    state.initial  = scene.camera;

    glfwSetWindowUserPointer(window, &state);
    glfwSetCharCallback(window, onChar);

    std::cout << "\nTeclas:\n"
              << "  + / -   zoom in / zoom out (muda a janela)\n"
              << "  0 ou P  camera principal\n";
    for (const View& v : scene.views)
        std::cout << "  " << static_cast<char>(std::toupper(static_cast<unsigned char>(v.key)))
                  << "       " << v.name << " (" << v.camera.projectionName() << ")\n";
    std::cout << "  Esc     fechar\n\n";

    while (!glfwWindowShouldClose(window))
    {
        if (state.dirty)
        {
            state.dirty = false;
            glfwSetWindowTitle(window, (std::string(title) + " - renderizando...").c_str());
            renderer.render(scene, framebuffer);
            glfwSetWindowTitle(window, (std::string(title) + " - " + state.viewName).c_str());
            std::cout << describe(state) << "\n";
        }

        drawFrame(window, framebuffer);
        glfwPollEvents();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
    }

    glfwDestroyWindow(window);
    glfwTerminate();
}
