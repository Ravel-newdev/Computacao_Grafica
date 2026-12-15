#define GL_SILENCE_DEPRECATION

#include "Display.h"
#include "SceneLoader.h"
#include "Primitive.h"

#include <GLFW/glfw3.h>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl2.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>


namespace
{
    // Layout da janela: imagem (500x500) a esquerda, painel de controles a direita,
    // painel de informacoes embaixo da imagem.
    constexpr int kPanelW = 400;
    constexpr int kWinH   = 760;

    // Cor -> ponteiro para 3 floats (ColorEdit3). Se a sua struct Color nao tiver
    // membros r,g,b, ajuste so esta funcao.
    inline float* rgb(Color& c) { return &c.r; }


    // ---------------------------------------------------------
    // Cria a janela e prepara o OpenGL
    // ---------------------------------------------------------

    GLFWwindow* createWindow(int winW, int winH, const char* title)
    {
        if (!glfwInit())
            throw std::runtime_error("Could not initialize GLFW.");

        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

        GLFWwindow* window = glfwCreateWindow(winW, winH, title, nullptr, nullptr);
        if (window == nullptr)
        {
            glfwTerminate();
            throw std::runtime_error("Could not create GLFW window.");
        }

        glfwMakeContextCurrent(window);
        glfwSwapInterval(1);

        glDisable(GL_DEPTH_TEST);
        glDisable(GL_LIGHTING);
        glClearColor(0.08f, 0.08f, 0.10f, 1.0f);

        // Coordenadas = unidades da janela, (0,0) no canto superior esquerdo
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0.0, winW, winH, 0.0, -1.0, 1.0);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        return window;
    }


    // Desenha o framebuffer no canto superior esquerdo, com dispW x dispH unidades
    void drawImage(GLFWwindow* window, const Framebuffer& fb, int dispW, int dispH)
    {
        int fbW, fbH, winW, winH;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        glfwGetWindowSize(window, &winW, &winH);

        glViewport(0, 0, fbW, fbH);
        glClear(GL_COLOR_BUFFER_BIT);

        float scaleX = (static_cast<float>(dispW) * fbW / winW) / fb.width();
        float scaleY = (static_cast<float>(dispH) * fbH / winH) / fb.height();

        glRasterPos2i(0, 0);
        glPixelZoom(scaleX, -scaleY);
        glDrawPixels(fb.width(), fb.height(), GL_RGB, GL_UNSIGNED_BYTE, fb.data());
        glPixelZoom(1.0f, 1.0f);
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
        bool            dirty          = true;
        bool            needsFinal     = false;
        bool            showingPreview = false;
        double          lastInputTime  = 0.0;
        std::string     pickInfo;
        int             dispW          = 500;       // tamanho da imagem na janela
        int             dispH          = 500;

        // interface
        std::map<const Object*, Matrix4> original;  // transformacao original de cada objeto
        std::vector<std::filesystem::path> sceneFiles;
        std::string     message;                    // ultimo aviso/erro mostrado no painel
        double          previewMs      = 0.0;
        double          finalMs        = 0.0;
    };

    constexpr float  kZoomStep      = 0.8f;
    constexpr double kFinalDelaySec = 0.6;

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

    constexpr const char* kLightKeys = "qwertyui";

    std::string describeLights(const Scene& s)
    {
        std::ostringstream o;
        o << "luzes: ambiente " << (s.ambientOn ? "ON" : "off");
        for (std::size_t i = 0; i < s.lights.size(); ++i)
            o << " | " << (i < 8 ? static_cast<char>(std::toupper(kLightKeys[i])) : '?')
              << " " << s.lights[i].typeName() << " " << (s.lights[i].enabled ? "ON" : "off");
        return o.str();
    }

    void buildOriginals(InteractiveState& st)
    {
        st.original.clear();
        for (const auto& o : st.scene->objects)
            if (auto* p = dynamic_cast<Primitive*>(o.get()))
                st.original.emplace(o.get(), p->transform());
    }

    void listSceneFiles(InteractiveState& st)
    {
        namespace fs = std::filesystem;
#ifdef SCENES_DIR
        fs::path dir(SCENES_DIR);
#else
        fs::path dir("scenes");
#endif
        st.sceneFiles.clear();
        std::error_code ec;
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
            if (it->path().extension() == ".txt")
                st.sceneFiles.push_back(it->path());
        std::sort(st.sceneFiles.begin(), st.sceneFiles.end());
    }


    // ---------------------------------------------------------
    // Salvar PNG
    // ---------------------------------------------------------

    void renderFinal(InteractiveState& st)
    {
        double t0 = glfwGetTime();
        st.renderer->render(*st.scene, *st.fb);
        st.finalMs         = (glfwGetTime() - t0) * 1000.0;
        st.dirty           = false;
        st.needsFinal      = false;
        st.showingPreview  = false;
    }

    void saveScreenshot(InteractiveState& st)
    {
        if (st.dirty || st.needsFinal)
            renderFinal(st);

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
            st.message = "Erro ao criar pasta: " + ec.message();
            std::cerr << st.message << "\n";
            return;
        }

        fs::path outPath;
        for (int i = 1; ; ++i)
        {
            std::ostringstream name;
            name << st.viewName << "_" << std::setw(3) << std::setfill('0') << i << ".png";
            outPath = dir / name.str();
            if (!fs::exists(outPath)) break;
        }

        if (st.fb->savePNG(outPath.string()))
        {
            st.message = "PNG salvo: " + outPath.filename().string();
            std::cout << "Screenshot (" << st.fb->width() << "x" << st.fb->height()
                      << ") salva em: " << outPath.string() << "\n";
        }
        else
        {
            st.message = "Falha ao salvar " + outPath.string();
            std::cerr << st.message << "\n";
        }
    }


    // ---------------------------------------------------------
    // Pick (item 5.1)
    // ---------------------------------------------------------

    void doPick(InteractiveState& st, int px, int py)
    {
        HitRecord hit;
        std::ostringstream o;
        if (st.renderer->pick(*st.scene, px, py, st.fb->width(), st.fb->height(), hit))
        {
            const Object* ob = hit.object;
            st.scene->selected = ob;
            o << ob->name();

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
            st.scene->selected = nullptr;
            std::cout << "PICK pixel(" << px << ", " << py << ") -> nenhum objeto (fundo)\n";
        }
        st.pickInfo = o.str();
        markDirty(st);
    }

    void onMouseButton(GLFWwindow* window, int button, int action, int /*mods*/)
    {
        auto* st = static_cast<InteractiveState*>(glfwGetWindowUserPointer(window));
        if (st == nullptr || button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;
        if (ImGui::GetIO().WantCaptureMouse) return;          // clique foi na interface

        double cx, cy;
        glfwGetCursorPos(window, &cx, &cy);
        if (cx < 0 || cy < 0 || cx >= st->dispW || cy >= st->dispH) return;  // fora da imagem

        int px = static_cast<int>(std::floor(cx * st->fb->width()  / st->dispW));
        int py = static_cast<int>(std::floor(cy * st->fb->height() / st->dispH));
        doPick(*st, px, py);
    }


    // ---------------------------------------------------------
    // Teclas (continuam funcionando)
    // ---------------------------------------------------------

    void loadView(InteractiveState& st, const Camera& cam, const std::string& name)
    {
        st.scene->camera = cam;
        st.viewName      = name;
        markDirty(st);
    }

    void onChar(GLFWwindow* window, unsigned int codepoint)
    {
        auto* st = static_cast<InteractiveState*>(glfwGetWindowUserPointer(window));
        if (st == nullptr || codepoint > 127) return;
        if (ImGui::GetIO().WantTextInput) return;             // digitando num campo

        char key = static_cast<char>(std::tolower(static_cast<int>(codepoint)));

        if (key == '+' || key == '=')      { st->scene->camera.scaleWindow(kZoomStep);        markDirty(*st); }
        else if (key == '-' || key == '_') { st->scene->camera.scaleWindow(1.0f / kZoomStep); markDirty(*st); }
        else if (key == 'a')               { st->scene->ambientOn = !st->scene->ambientOn;    markDirty(*st); }
        else if (key == 's')               { saveScreenshot(*st); }
        else if (std::strchr(kLightKeys, key) != nullptr
                 && static_cast<std::size_t>(std::strchr(kLightKeys, key) - kLightKeys) < st->scene->lights.size())
        {
            auto i = static_cast<std::size_t>(std::strchr(kLightKeys, key) - kLightKeys);
            st->scene->lights[i].enabled = !st->scene->lights[i].enabled;
            markDirty(*st);
        }
        else if (key == '0' || key == 'p')
            loadView(*st, st->initial, "principal");
        else
        {
            for (const View& v : st->scene->views)
                if (v.key == key) { loadView(*st, v.camera, v.name); break; }
        }
    }


    // ---------------------------------------------------------
    // Interface (item 5.2)
    // ---------------------------------------------------------

    Primitive* selectedPrimitive(InteractiveState& st)
    {
        if (!st.scene->selected) return nullptr;
        for (auto& o : st.scene->objects)
            if (o.get() == st.scene->selected)
                return dynamic_cast<Primitive*>(o.get());
        return nullptr;
    }

    // M' = T * M  (a nova transformacao age depois das que o objeto ja tem)
    void applyToSelected(InteractiveState& st, Primitive* prim, const Matrix4& T)
    {
        Matrix4 old = prim->transform();
        try
        {
            prim->setTransform(T * old);
            st.message.clear();
            markDirty(st);
        }
        catch (const std::exception& e)
        {
            prim->setTransform(old);
            st.message = std::string("Transformacao invalida: ") + e.what();
        }
    }

    void guiCamera(InteractiveState& st)
    {
        Camera& cam = st.scene->camera;

        Vector3 e = cam.getEye(), a = cam.getAt(), u = cam.getUp();
        float E[3] = {e.x, e.y, e.z}, A[3] = {a.x, a.y, a.z}, U[3] = {u.x, u.y, u.z};

        bool ch = false;
        ch |= ImGui::DragFloat3("Eye", E, 0.1f);
        ch |= ImGui::DragFloat3("At",  A, 0.1f);
        ch |= ImGui::DragFloat3("Up",  U, 0.05f);
        if (ch)
        {
            // w = Eye - At ; Up nao pode ser paralelo a w (base degenerada)
            float wx = E[0]-A[0], wy = E[1]-A[1], wz = E[2]-A[2];
            float cx = U[1]*wz - U[2]*wy, cy = U[2]*wx - U[0]*wz, cz = U[0]*wy - U[1]*wx;
            float lenCross = std::sqrt(cx*cx + cy*cy + cz*cz);
            if (lenCross > 1e-4f)
            {
                cam.setLookAt(Vector3{E[0], E[1], E[2]}, Vector3{A[0], A[1], A[2]}, Vector3{U[0], U[1], U[2]});
                markDirty(st);
            }
        }

        float d = cam.getFocalDistance();
        if (ImGui::SliderFloat("d (dist. focal)", &d, 0.5f, 30.0f))
        {
            cam.setFocalDistance(d);
            markDirty(st);
        }

        float W[4] = {cam.getXmin(), cam.getXmax(), cam.getYmin(), cam.getYmax()};
        if (ImGui::DragFloat4("janela xmin xmax ymin ymax", W, 0.01f)
            && W[0] < W[1] && W[2] < W[3])
        {
            cam.setWindow(W[0], W[1], W[2], W[3]);
            markDirty(st);
        }

        if (ImGui::Button("Zoom in (+)"))   { cam.scaleWindow(kZoomStep);        markDirty(st); }
        ImGui::SameLine();
        if (ImGui::Button("Zoom out (-)"))  { cam.scaleWindow(1.0f / kZoomStep); markDirty(st); }
        ImGui::SameLine();
        if (ImGui::Button("Principal (0)")) { loadView(st, st.initial, "principal"); }
    }

    void guiProjection(InteractiveState& st)
    {
        Camera& cam = st.scene->camera;

        if (ImGui::Button("Perspectiva"))
        { cam.setProjection(Projection::Perspective); markDirty(st); }
        ImGui::SameLine();
        if (ImGui::Button("Ortografica"))
        { cam.setProjection(Projection::Orthographic); markDirty(st); }
        ImGui::SameLine();
        if (ImGui::Button("Obliqua"))
        { cam.setProjection(Projection::Oblique, cam.obliqueAngle(), cam.obliqueScale()); markDirty(st); }

        if (cam.projection() == Projection::Oblique)
        {
            float ang = cam.obliqueAngle(), esc = cam.obliqueScale();
            bool ch = ImGui::SliderFloat("angulo (graus)", &ang, 0.0f, 90.0f);
            ch |= ImGui::SliderFloat("escala (1=cavaleira, 0.5=cabinet)", &esc, 0.0f, 1.0f);
            if (ch) { cam.setProjection(Projection::Oblique, ang, esc); markDirty(st); }
        }

        ImGui::SeparatorText("Vistas da cena (demonstracao)");
        for (const View& v : st.scene->views)
        {
            char label[160];
            std::snprintf(label, sizeof(label), "[%c] %s",
                          static_cast<char>(std::toupper(static_cast<unsigned char>(v.key))),
                          v.name.c_str());
            if (ImGui::Button(label)) loadView(st, v.camera, v.name);
        }
    }

    void guiLights(InteractiveState& st)
    {
        Scene& sc = *st.scene;

        if (ImGui::Checkbox("Ambiente (A)", &sc.ambientOn)) markDirty(st);
        ImGui::SameLine();
        if (ImGui::ColorEdit3("##amb", rgb(sc.ambientLight), ImGuiColorEditFlags_NoInputs))
            markDirty(st);

        for (std::size_t i = 0; i < sc.lights.size(); ++i)
        {
            Light& L = sc.lights[i];
            ImGui::PushID(static_cast<int>(i));
            ImGui::Separator();

            char label[64];
            std::snprintf(label, sizeof(label), "%c: %s",
                          i < 8 ? static_cast<char>(std::toupper(kLightKeys[i])) : '?',
                          L.typeName());
            if (ImGui::Checkbox(label, &L.enabled)) markDirty(st);
            ImGui::SameLine();
            if (ImGui::ColorEdit3("##cor", rgb(L.intensity), ImGuiColorEditFlags_NoInputs))
                markDirty(st);

            if (L.type != LightType::Directional)
            {
                float p[3] = {L.position.x, L.position.y, L.position.z};
                if (ImGui::DragFloat3("posicao", p, 0.05f))
                {
                    L.position = Vector3{p[0], p[1], p[2]};
                    markDirty(st);
                }
            }
            if (L.type != LightType::Point)
            {
                float d[3] = {L.direction.x, L.direction.y, L.direction.z};
                if (ImGui::DragFloat3("direcao", d, 0.02f))
                {
                    float len = std::sqrt(d[0]*d[0] + d[1]*d[1] + d[2]*d[2]);
                    if (len > 1e-4f)
                    {
                        L.direction = Vector3{d[0]/len, d[1]/len, d[2]/len};
                        markDirty(st);
                    }
                }
            }
            if (L.type == LightType::Spot)
            {
                if (ImGui::SliderFloat("meia-abertura", &L.halfAngleDeg, 2.0f, 80.0f))
                    markDirty(st);
            }
            ImGui::PopID();
        }
    }

    void guiObject(InteractiveState& st)
    {
        const Object* sel = st.scene->selected;
        if (!sel)
        {
            ImGui::TextWrapped("Clique em um objeto da imagem para seleciona-lo (pick).");
            return;
        }

        ImGui::Text("Objeto: %s", sel->name().c_str());
        ImGui::Text("Tipo: %s   Material: %s", sel->kind().c_str(), sel->materialName().c_str());

        Vector3 mn, mx;
        sel->worldBounds(mn, mx);
        ImGui::Text("Caixa: (%.2f, %.2f, %.2f) a (%.2f, %.2f, %.2f)", mn.x, mn.y, mn.z, mx.x, mx.y, mx.z);
        if (mn.x < 0.1f - 1e-3f || mn.y < 0.1f - 1e-3f || mn.z < 0.1f - 1e-3f)
            ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.3f, 1.0f), "Atencao: pode sair do 1o octante (item 1.2)");

        Primitive* prim = selectedPrimitive(st);
        if (!prim) return;

        Vector3 c{(mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f, (mn.z + mx.z) * 0.5f};
        Matrix4 toC  = Matrix4::translation(c.x, c.y, c.z);
        Matrix4 fromC = Matrix4::translation(-c.x, -c.y, -c.z);

        static float tr[3] = {0, 0, 0};
        static int   axisSel = 1;
        static float angCoord = 15.0f;
        static float axis[3] = {0, 1, 0};
        static float angArb = 15.0f;
        static float sc3[3] = {1.2f, 1.2f, 1.2f};
        static float sh[6] = {0.3f, 0, 0, 0, 0, 0};
        static float mp[3] = {10, 0, 10};
        static float mnrm[3] = {1, 0, 1};

        ImGui::SeparatorText("Transformacoes (em torno do centro do objeto)");

        ImGui::PushID("transf");
        ImGui::DragFloat3("##t", tr, 0.05f);
        ImGui::SameLine();
        if (ImGui::Button("Translacao"))
            applyToSelected(st, prim, Matrix4::translation(tr[0], tr[1], tr[2]));

        ImGui::Combo("eixo", &axisSel, "X\0Y\0Z\0");
        ImGui::DragFloat("graus##coord", &angCoord, 0.5f);
        ImGui::SameLine();
        if (ImGui::Button("Rotacao x/y/z"))
        {
            Matrix4 R = axisSel == 0 ? Matrix4::rotationX(angCoord)
                      : axisSel == 1 ? Matrix4::rotationY(angCoord)
                                     : Matrix4::rotationZ(angCoord);
            applyToSelected(st, prim, toC * R * fromC);
        }

        ImGui::DragFloat3("eixo arbitrario", axis, 0.05f);
        ImGui::DragFloat("graus##arb", &angArb, 0.5f);
        ImGui::SameLine();
        if (ImGui::Button("Rotacao arbitraria"))
        {
            if (std::fabs(axis[0]) + std::fabs(axis[1]) + std::fabs(axis[2]) > 1e-4f)
                applyToSelected(st, prim,
                    Matrix4::rotationAxisAt(c, Vector3{axis[0], axis[1], axis[2]}, angArb));
        }

        ImGui::DragFloat3("##s", sc3, 0.02f);
        ImGui::SameLine();
        if (ImGui::Button("Escala"))
            applyToSelected(st, prim, toC * Matrix4::scale(sc3[0], sc3[1], sc3[2]) * fromC);

        ImGui::DragFloat3("xy xz yx", sh, 0.02f);
        ImGui::DragFloat3("yz zx zy", sh + 3, 0.02f);
        if (ImGui::Button("Cisalhamento"))
            applyToSelected(st, prim,
                toC * Matrix4::shear(sh[0], sh[1], sh[2], sh[3], sh[4], sh[5]) * fromC);

        ImGui::DragFloat3("ponto do plano", mp, 0.05f);
        ImGui::DragFloat3("normal do plano", mnrm, 0.05f);
        if (ImGui::Button("Espelho"))
        {
            if (std::fabs(mnrm[0]) + std::fabs(mnrm[1]) + std::fabs(mnrm[2]) > 1e-4f)
                applyToSelected(st, prim,
                    Matrix4::reflection(Vector3{mp[0], mp[1], mp[2]}, Vector3{mnrm[0], mnrm[1], mnrm[2]}));
        }
        ImGui::PopID();

        ImGui::Spacing();
        auto it = st.original.find(sel);
        if (it != st.original.end() && ImGui::Button("Restaurar este objeto"))
        {
            prim->setTransform(it->second);
            st.message.clear();
            markDirty(st);
        }
    }

    void guiScenes(InteractiveState& st)
    {
        if (st.sceneFiles.empty()) { ImGui::TextDisabled("Nenhum .txt em scenes/"); return; }

        for (const auto& f : st.sceneFiles)
        {
            if (!ImGui::Button(f.filename().string().c_str())) continue;
            try
            {
                Scene fresh = SceneLoader::loadFromFile(f.string());
                *st.scene   = fresh;
                st.initial  = st.scene->camera;
                st.pickInfo.clear();
                buildOriginals(st);
                loadView(st, st.initial, "principal");
                st.message = "Cena carregada: " + f.filename().string();
            }
            catch (const std::exception& e)
            {
                st.message = std::string("Erro ao carregar cena: ") + e.what();
            }
        }
    }

    void drawGui(InteractiveState& st)
    {
        // ---- painel de controles (direita) ----
        ImGui::SetNextWindowPos(ImVec2(static_cast<float>(st.dispW), 0));
        ImGui::SetNextWindowSize(ImVec2(static_cast<float>(kPanelW), static_cast<float>(kWinH)));
        ImGui::Begin("Controles", nullptr,
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

        if (ImGui::CollapsingHeader("Projecao e vistas", ImGuiTreeNodeFlags_DefaultOpen)) guiProjection(st);
        if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen))            guiCamera(st);
        if (ImGui::CollapsingHeader("Luzes"))                                              guiLights(st);
        if (ImGui::CollapsingHeader("Objeto selecionado (pick)", ImGuiTreeNodeFlags_DefaultOpen)) guiObject(st);

        if (ImGui::CollapsingHeader("Render"))
        {
            if (ImGui::Button("Renderizar agora"))
            {
                renderFinal(st);
            }
            ImGui::SameLine();
            if (ImGui::Button("Salvar PNG (S)")) saveScreenshot(st);
            ImGui::Text("Imagem final: %dx%d", st.fb->width(), st.fb->height());
            ImGui::Text("Preview: %.0f ms   Final: %.0f ms", st.previewMs, st.finalMs);
        }
        if (ImGui::CollapsingHeader("Cena (scenes/)")) guiScenes(st);

        ImGui::End();

        // ---- painel de informacoes (embaixo da imagem) ----
        ImGui::SetNextWindowPos(ImVec2(0, static_cast<float>(st.dispH)));
        ImGui::SetNextWindowSize(ImVec2(static_cast<float>(st.dispW), static_cast<float>(kWinH - st.dispH)));
        ImGui::Begin("Informacoes", nullptr,
                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
        ImGui::TextWrapped("%s", describe(st).c_str());
        ImGui::Separator();
        ImGui::TextWrapped("%s", describeLights(*st.scene).c_str());
        ImGui::Separator();
        ImGui::TextWrapped("Selecionado: %s", st.pickInfo.empty() ? "(nenhum)" : st.pickInfo.c_str());
        ImGui::TextWrapped("%s", st.showingPreview ? "Mostrando preview (a imagem final vem em instantes)"
                                                   : "Mostrando imagem final");
        if (!st.message.empty())
            ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "%s", st.message.c_str());
        ImGui::End();
    }
}


void Display::show(const Framebuffer& framebuffer, const char* title)
{
    GLFWwindow* window = createWindow(framebuffer.width(), framebuffer.height(), title);

    while (!glfwWindowShouldClose(window))
    {
        drawImage(window, framebuffer, framebuffer.width(), framebuffer.height());
        glfwSwapBuffers(window);
        glfwPollEvents();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, GLFW_TRUE);
    }

    glfwDestroyWindow(window);
    glfwTerminate();
}


void Display::run(Scene& scene,
                  Framebuffer& framebuffer,
                  const Renderer& renderer,
                  const char* title)
{
    GLFWwindow* window = createWindow(framebuffer.width() + kPanelW, kWinH, title);

    Framebuffer previewFb(std::max(1, framebuffer.width()  / 2),
                          std::max(1, framebuffer.height() / 2));

    InteractiveState state;
    state.scene         = &scene;
    state.fb            = &framebuffer;
    state.renderer      = &renderer;
    state.initial       = scene.camera;
    state.lastInputTime = glfwGetTime();
    state.dispW         = framebuffer.width();
    state.dispH         = framebuffer.height();
    buildOriginals(state);
    listSceneFiles(state);

    // Callbacks proprios ANTES do ImGui: com install_callbacks=true o ImGui
    // encadeia os callbacks que ja existiam.
    glfwSetWindowUserPointer(window, &state);
    glfwSetCharCallback(window, onChar);
    glfwSetMouseButtonCallback(window, onMouseButton);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;                 // nao cria imgui.ini
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL2_Init();

    std::cout << "\nInterface: painel a direita; teclas continuam valendo "
                 "(+ - 0 P A Q W E ... S, vistas) quando nenhum campo esta em edicao.\n\n";

    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();

        ImGui_ImplOpenGL2_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        drawGui(state);
        ImGui::Render();

        if (state.dirty)
        {
            state.dirty          = false;
            state.needsFinal     = true;
            state.showingPreview = true;
            state.lastInputTime  = glfwGetTime();

            double t0 = glfwGetTime();
            renderer.render(scene, previewFb);
            state.previewMs = (glfwGetTime() - t0) * 1000.0;

            std::string status = "preview " + std::to_string(previewFb.width())
                               + "x" + std::to_string(previewFb.height());
            glfwSetWindowTitle(window, makeTitle(title, state, status).c_str());
        }
        else if (state.needsFinal && (glfwGetTime() - state.lastInputTime) >= kFinalDelaySec)
        {
            glfwSetWindowTitle(window, makeTitle(title, state, "renderizando...").c_str());
            renderFinal(state);
            glfwSetWindowTitle(window, makeTitle(title, state, "").c_str());
        }

        drawImage(window, state.showingPreview ? previewFb : framebuffer, state.dispW, state.dispH);
        ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS && !io.WantTextInput)
            glfwSetWindowShouldClose(window, GLFW_TRUE);
    }

    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
}