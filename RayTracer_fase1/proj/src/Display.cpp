#define GL_SILENCE_DEPRECATION

#include "Display.h"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <iomanip>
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
        Scene*          scene          = nullptr;
        Framebuffer*    fb             = nullptr;   // resolucao final (500x500)
        const Renderer* renderer       = nullptr;
        Camera          initial;                    // camera principal (tecla 0 ou P)
        std::string     viewName       = "principal";
        bool            dirty          = true;      // precisa renderizar a pre-visualizacao
        bool            needsFinal     = false;     // falta renderizar a imagem final (500x500)
        bool            showingPreview = false;     // mostra o buffer reduzido na janela
        double          lastInputTime  = 0.0;       // instante da ultima interacao
        std::string     pickInfo;                   // texto do ultimo pick (vai no titulo)
    };

    constexpr float  kZoomStep      = 0.8f;         // + : janela x 0.8   - : janela / 0.8
    constexpr double kFinalDelaySec = 0.6;         // espera apos interacao antes de renderizar 500x500

    void markDirty(InteractiveState& st)
    {
        st.dirty         = true;
        st.needsFinal    = false;
        st.lastInputTime = glfwGetTime();
    }

    std::string makeTitle(const char* base, const InteractiveState& st, const std::string& status)
    {
        std::string t = std::string(base) + " - " + st.viewName;
        if (!status.empty())      t += " [" + status + "]";
        if (!st.pickInfo.empty()) t += " | selecionado: " + st.pickInfo;
        return t;
    }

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

    // Teclas das luzes: Q W E R T Y U I  = luzes 1..8 (na ordem do arquivo)
    constexpr const char* kLightKeys = "qwertyui";

    std::string describeLights(const Scene& s)
    {
        std::ostringstream o;
        o << "  luzes: ambiente " << (s.ambientOn ? "ON" : "off");
        for (std::size_t i = 0; i < s.lights.size(); ++i)
            o << " | " << (i < 8 ? static_cast<char>(std::toupper(kLightKeys[i])) : '?')
              << " " << s.lights[i].typeName() << " " << (s.lights[i].enabled ? "ON" : "off");
        return o.str();
    }

    // Clique esquerdo = pick (item 5.1). GLFW da a posicao do cursor com a origem no
    // canto SUPERIOR esquerdo da janela, a mesma convencao do Framebuffer, entao
    // nao precisa inverter o y (no GLUT era preciso: y = altura - y).
    // A janela pode ter tamanho diferente da imagem (monitor HiDPI/redimensionada),
    // por isso a posicao e convertida proporcionalmente para pixel da imagem.
    void onMouseButton(GLFWwindow* window, int button, int action, int /*mods*/)
    {
        auto* st = static_cast<InteractiveState*>(glfwGetWindowUserPointer(window));
        if (st == nullptr || button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;

        double cx, cy;
        int    winW, winH;
        glfwGetCursorPos(window, &cx, &cy);
        glfwGetWindowSize(window, &winW, &winH);
        if (winW <= 0 || winH <= 0) return;

        int px = static_cast<int>(std::floor(cx * st->fb->width()  / winW));
        int py = static_cast<int>(std::floor(cy * st->fb->height() / winH));

        HitRecord hit;
        std::ostringstream o;
        if (st->renderer->pick(*st->scene, px, py, st->fb->width(), st->fb->height(), hit))
        {
            const Object* ob = hit.object;
            st->scene->selected = ob;
            o << ob->name();

            // Textura do material (se tiver): so o nome do arquivo, sem a pasta
            std::string tex;
            const Material* m = hit.material;
            if (m && m->texture)
            {
                std::string f = m->texture->filename();
                size_t slash = f.find_last_of("/\\");
                tex = (slash == std::string::npos) ? f : f.substr(slash + 1);
                o << " [textura: " << tex << "]";
            }

            std::cout << "PICK pixel(" << px << ", " << py << ") -> '" << ob->name()
                      << "'  tipo=" << ob->kind() << "  material=" << ob->materialName();
            if (!tex.empty())
                std::cout << "  textura=" << tex
                          << " (" << m->texture->width() << "x" << m->texture->height()
                          << ", repete " << m->repeatU << "x" << m->repeatV
                          << ", uv=(" << hit.u << ", " << hit.v << "))";
            std::cout << "  ponto=(" << hit.point.x << ", " << hit.point.y << ", " << hit.point.z << ")"
                      << "  distancia=" << hit.t << "\n";
        }
        else
        {
            st->scene->selected = nullptr;
            std::cout << "PICK pixel(" << px << ", " << py << ") -> nenhum objeto (fundo)\n";
        }
        st->pickInfo = o.str();
        markDirty(*st);
    }

    void onChar(GLFWwindow* window, unsigned int codepoint)
    {
        auto* st = static_cast<InteractiveState*>(glfwGetWindowUserPointer(window));
        if (st == nullptr || codepoint > 127) return;

        char key = static_cast<char>(std::tolower(static_cast<int>(codepoint)));

        if (key == '+' || key == '=')
        {
            st->scene->camera.scaleWindow(kZoomStep);
            markDirty(*st);
        }
        else if (key == '-' || key == '_')
        {
            st->scene->camera.scaleWindow(1.0f / kZoomStep);
            markDirty(*st);
        }
        else if (key == 'a')
        {
            st->scene->ambientOn = !st->scene->ambientOn;
            markDirty(*st);
        }
        else if (key == 's')
        {
            // Garante que o buffer final (500x500) esta atualizado antes de salvar
            if (st->dirty || st->needsFinal)
            {
                st->renderer->render(*st->scene, *st->fb);
                st->dirty          = false;
                st->needsFinal     = false;
                st->showingPreview = false;
            }

            namespace fs = std::filesystem;
#ifdef SCREENSHOTS_DIR
            fs::path dir(SCREENSHOTS_DIR);
#else
            fs::path dir("screenshots");
#endif
            std::error_code ec;
            fs::create_directories(dir, ec);
            if (ec)
            {
                std::cerr << "Erro ao criar pasta '" << dir.string()
                          << "': " << ec.message() << "\n";
                return;
            }

            // Gera nome sequencial para nao sobrescrever capturas anteriores
            fs::path outPath;
            for (int i = 1; ; ++i)
            {
                std::ostringstream name;
                name << st->viewName << "_" << std::setw(3) << std::setfill('0') << i << ".png";
                outPath = dir / name.str();
                if (!fs::exists(outPath)) break;
            }

            if (st->fb->savePNG(outPath.string()))
            {
                std::cout << "Screenshot (" << st->fb->width() << "x" << st->fb->height()
                          << ") salva em: " << outPath.string() << "\n";
            }
            else
            {
                std::cerr << "Falha ao salvar screenshot em: " << outPath.string() << "\n";
            }
        }
        else if (std::strchr(kLightKeys, key) != nullptr
                 && static_cast<std::size_t>(std::strchr(kLightKeys, key) - kLightKeys) < st->scene->lights.size())
        {
            auto i = static_cast<std::size_t>(std::strchr(kLightKeys, key) - kLightKeys);
            st->scene->lights[i].enabled = !st->scene->lights[i].enabled;
            markDirty(*st);
        }
        else if (key == '0' || key == 'p')
        {
            st->scene->camera = st->initial;
            st->viewName      = "principal";
            markDirty(*st);
        }
        else
        {
            for (const View& v : st->scene->views)
            {
                if (v.key == key)
                {
                    st->scene->camera = v.camera;
                    st->viewName      = v.name;
                    markDirty(*st);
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

    // Framebuffer reduzido (250x250 para janela 500x500) usado na pre-visualizacao
    Framebuffer previewFb(std::max(1, framebuffer.width()  / 2),
                          std::max(1, framebuffer.height() / 2));

    InteractiveState state;
    state.scene         = &scene;
    state.fb            = &framebuffer;
    state.renderer      = &renderer;
    state.initial       = scene.camera;
    state.lastInputTime = glfwGetTime();

    glfwSetWindowUserPointer(window, &state);
    glfwSetCharCallback(window, onChar);
    glfwSetMouseButtonCallback(window, onMouseButton);

    std::cout << "\nTeclas:\n"
              << "  + / -   zoom in / zoom out (muda a janela)\n"
              << "  0 ou P  camera principal\n"
              << "  clique  pick: seleciona o objeto sob o mouse (clique no fundo limpa)\n";
    for (const View& v : scene.views)
        std::cout << "  " << static_cast<char>(std::toupper(static_cast<unsigned char>(v.key)))
                  << "       " << v.name << " (" << v.camera.projectionName() << ")\n";
    std::cout << "  A       liga/desliga a luz ambiente\n";
    for (std::size_t i = 0; i < scene.lights.size() && i < 8; ++i)
        std::cout << "  " << static_cast<char>(std::toupper(kLightKeys[i]))
                  << "       liga/desliga a luz " << (i + 1) << " (" << scene.lights[i].typeName() << ")\n";
    std::cout << "  S       salvar PNG (" << framebuffer.width() << "x" << framebuffer.height() << ")\n"
              << "  Esc     fechar\n\n";

    while (!glfwWindowShouldClose(window))
    {
        if (state.dirty)
        {
            state.dirty          = false;
            state.needsFinal     = true;
            state.showingPreview = true;
            state.lastInputTime  = glfwGetTime();

            renderer.render(scene, previewFb);

            std::string status = "preview " + std::to_string(previewFb.width())
                               + "x" + std::to_string(previewFb.height());
            glfwSetWindowTitle(window, makeTitle(title, state, status).c_str());
            std::cout << describe(state) << "\n" << describeLights(scene) << "\n";
        }
        else if (state.needsFinal && (glfwGetTime() - state.lastInputTime) >= kFinalDelaySec)
        {
            state.needsFinal = false;

            std::string status = "renderizando " + std::to_string(framebuffer.width())
                               + "x" + std::to_string(framebuffer.height()) + "...";
            glfwSetWindowTitle(window, makeTitle(title, state, status).c_str());

            renderer.render(scene, framebuffer);
            state.showingPreview = false;
            glfwSetWindowTitle(window, makeTitle(title, state, "").c_str());
        }

        drawFrame(window, state.showingPreview ? previewFb : framebuffer);
        glfwPollEvents();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
    }

    glfwDestroyWindow(window);
    glfwTerminate();
}
