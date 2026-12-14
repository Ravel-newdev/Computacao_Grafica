#include "SceneLoader.h"
#include "Sphere.h"
#include "Cylinder.h"
#include "Cone.h"
#include "Mesh.h"
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <vector>

/*
 * Formato da cena (resumo; exemplos na pasta scenes). '#' inicia comentario de linha.
 *
 *   camera  Eye(3) At(3) Up(3) d          janela  xmin xmax ymin ymax
 *   projection perspective | orthographic | oblique [angulo escala]
 *   ambient r g b      background r g b
 *
 *   light point       x y z  r g b                  (pontual)
 *   light spot        x y z  dx dy dz  meia_abertura_graus  r g b
 *   light directional dx dy dz  r g b               (d = para onde a luz aponta)
 *   light x y z r g b                               (formato antigo = pontual)
 *
 *   view <tecla> <nome>                      vista ligada a uma tecla; comeca como
 *       camera ... / janela ... / projection ...   copia da camera principal e muda
 *   endview                                  so o que for escrito dentro dela
 *
 *   material <nome> ka(3) kd(3) ks(3) brilho [textura]
 *       textura (opcional, no fim da MESMA linha): caminho de uma imagem .png/.jpg,
 *       relativo a pasta do arquivo de cena (ou a pasta acima dela, ou absoluto).
 *       Depois do caminho, opcional: repeticoes em u e v (um numero = os dois).
 *       Ex.: material neve ... 8  textures/lajotascomneve.jpg  8 6.5
 *
 *   object <tipo> <nome> <material>
 *       <transformacoes, uma por linha ou todas seguidas>
 *   end
 *
 *   group <nome> ... endgroup               (objetos definidos dentro entram no grupo)
 *   instance <grupo> <sufixo>  <transformacoes>  end
 *       copia todos os objetos do grupo aplicando as transformacoes EXTRAS depois
 *       das originais de cada objeto (ex.: mirror, para o boneco gemeo)
 *
 *   sphere cx cy cz r ka kd ks n            (formato antigo, continua valendo)
 *
 * Tipos:  sphere  cylinder  cone  box  quad  roof  octahedron   (ver as classes)
 *
 * Transformacoes (cada uma e aplicada DEPOIS das anteriores, na ordem escrita):
 *   translate x y z            scale sx sy sz
 *   rotatex graus   rotatey graus   rotatez graus
 *   rotateaxis ax ay az graus                          (quaternio, eixo pela origem)
 *   rotateaxisat px py pz ax ay az graus               (eixo passando por p)
 *   rotatefromto ax ay az bx by bz                     (leva a direcao a na direcao b)
 *   shear xy xz yx yz zx zy
 *   mirror px py pz nx ny nz                           (plano por p com normal n)
 */

namespace{

// ---------------------------------------------------------------- leitura
bool nextToken(std::istream& in,std::string& t){
    while(in>>t){
        if(t[0]=='#'){ std::string rest; std::getline(in,rest); continue; }
        return true;
    }
    return false;
}

std::string needToken(std::istream& in,const char* ctx){
    std::string t;
    if(!nextToken(in,t))
        throw std::runtime_error(std::string("Cena: fim do arquivo inesperado em ")+ctx);
    return t;
}

float num(std::istream& in,const char* ctx){
    float x;
    if(!(in>>x)) throw std::runtime_error(std::string("Cena: numero esperado em ")+ctx);
    return x;
}

Vector3 v3(std::istream& in,const char* ctx){
    float x=num(in,ctx); float y=num(in,ctx); float z=num(in,ctx);
    return {x,y,z};
}

Color col(std::istream& in,const char* ctx){
    float r=num(in,ctx); float g=num(in,ctx); float b=num(in,ctx);
    return {r,g,b};
}

// ------------------------------------------------------------------ camera
// Se 'cmd' for um comando de camera (camera, janela, projection), le os argumentos
// e altera 'cam'. Devolve false se 'cmd' nao for de camera.
bool cameraToken(const std::string& cmd,std::istream& in,Camera& cam){
    if(cmd=="camera"){
        Vector3 e=v3(in,"camera"),l=v3(in,"camera"),u=v3(in,"camera");
        float d=num(in,"camera");
        cam.setLookAt(e,l,u);
        cam.setFocalDistance(d);
    }else if(cmd=="janela"){
        float x0=num(in,"janela"),x1=num(in,"janela"),y0=num(in,"janela"),y1=num(in,"janela");
        cam.setWindow(x0,x1,y0,y1);
    }else if(cmd=="projection"){
        std::string kind=needToken(in,"projection");
        if(kind=="perspective")       cam.setProjection(Projection::Perspective);
        else if(kind=="orthographic") cam.setProjection(Projection::Orthographic);
        else if(kind=="oblique"){
            float ang=num(in,"projection oblique (angulo)");
            float esc=num(in,"projection oblique (escala)");
            cam.setProjection(Projection::Oblique,ang,esc);
        }else throw std::runtime_error("Cena: projecao desconhecida '"+kind+
            "' (use perspective, orthographic ou oblique)");
    }else return false;
    return true;
}

// ---------------------------------------------------------- transformacoes
// Se 'cmd' for uma transformacao, le os argumentos e faz M = T * M.
bool applyTransform(const std::string& cmd,std::istream& in,Matrix4& M){
    Matrix4 T;
    if(cmd=="translate"){
        Vector3 t=v3(in,"translate");
        T=Matrix4::translation(t.x,t.y,t.z);
    }else if(cmd=="scale"){
        Vector3 s=v3(in,"scale");
        T=Matrix4::scale(s.x,s.y,s.z);
    }else if(cmd=="rotatex"){ T=Matrix4::rotationX(num(in,"rotatex"));
    }else if(cmd=="rotatey"){ T=Matrix4::rotationY(num(in,"rotatey"));
    }else if(cmd=="rotatez"){ T=Matrix4::rotationZ(num(in,"rotatez"));
    }else if(cmd=="rotateaxis"){
        Vector3 a=v3(in,"rotateaxis"); float g=num(in,"rotateaxis");
        T=Matrix4::rotationAxis(a,g);
    }else if(cmd=="rotateaxisat"){
        Vector3 p=v3(in,"rotateaxisat"); Vector3 a=v3(in,"rotateaxisat");
        float g=num(in,"rotateaxisat");
        T=Matrix4::rotationAxisAt(p,a,g);
    }else if(cmd=="rotatefromto"){
        Vector3 a=v3(in,"rotatefromto"); Vector3 b=v3(in,"rotatefromto");
        T=Matrix4::rotationFromTo(a,b);
    }else if(cmd=="shear"){
        float xy=num(in,"shear"),xz=num(in,"shear"),yx=num(in,"shear");
        float yz=num(in,"shear"),zx=num(in,"shear"),zy=num(in,"shear");
        T=Matrix4::shear(xy,xz,yx,yz,zx,zy);
    }else if(cmd=="mirror"){
        Vector3 p=v3(in,"mirror"); Vector3 n=v3(in,"mirror");
        T=Matrix4::reflection(p,n);
    }else return false;

    M = T*M;
    return true;
}

// Le transformacoes ate 'end'
void readTransforms(std::istream& in,Matrix4& M,const std::string& ctx){
    for(;;){
        std::string t=needToken(in,ctx.c_str());
        if(t=="end") return;
        if(!applyTransform(t,in,M))
            throw std::runtime_error("Cena: transformacao desconhecida '"+t+"' em "+ctx);
    }
}

// ------------------------------------------------------------------ objetos
struct ObjDesc{
    std::string type,name,material;
    Matrix4     model;
};

std::shared_ptr<Primitive> makeShape(const std::string& type,const Material& m){
    if(type=="sphere")     return std::make_shared<Sphere>(m);
    if(type=="cylinder")   return std::make_shared<Cylinder>(m);
    if(type=="cone")       return std::make_shared<Cone>(m);
    if(type=="box")        return std::make_shared<Mesh>(Mesh::box(m));
    if(type=="quad")       return std::make_shared<Mesh>(Mesh::quad(m));
    if(type=="roof")       return std::make_shared<Mesh>(Mesh::roof(m));
    if(type=="octahedron") return std::make_shared<Mesh>(Mesh::octahedron(m));
    throw std::runtime_error("Cena: tipo de objeto desconhecido '"+type+
        "' (use sphere, cylinder, cone, box, quad, roof ou octahedron)");
}

// Item 1.2: avisa se algum vertice (caixa envolvente conservadora) sai do 1o octante
void warnOctant(const Object& o){
    constexpr float kMin = 0.1f - 1e-3f;
    Vector3 mn,mx;
    o.worldBounds(mn,mx);
    if(mn.x<kMin||mn.y<kMin||mn.z<kMin)
        std::cerr<<"AVISO: '"<<o.name()<<"' pode sair do primeiro octante (minimo = "
                 <<mn.x<<", "<<mn.y<<", "<<mn.z<<"); esperado x,y,z >= 0.1\n";
}

struct Loader{
    Scene scene;
    std::map<std::string,Material> materials;
    std::map<std::string,std::vector<ObjDesc>> groups;
    std::vector<ObjDesc>* currentGroup=nullptr;
    int legacyCount=0;
    std::filesystem::path sceneDir;                              // pasta do arquivo de cena
    std::map<std::string,std::shared_ptr<Texture>> textureCache;  // mesmo arquivo = 1 carga

    // Acha o arquivo (pasta da cena, pasta acima, ou como escrito) e carrega uma vez so
    const Texture* texture(const std::string& file){
        namespace fs=std::filesystem;
        fs::path p(file);
        fs::path found;
        if(p.is_absolute()) found=p;
        else for(const fs::path& c : {sceneDir/p, sceneDir.parent_path()/p, p})
            if(fs::exists(c)){ found=c; break; }
        if(found.empty() || !fs::exists(found))
            throw std::runtime_error("Cena: textura nao encontrada '"+file+"'");

        std::string key=fs::weakly_canonical(found).string();
        auto it=textureCache.find(key);
        if(it!=textureCache.end()) return it->second.get();

        auto tex=std::make_shared<Texture>(key);    // lanca excecao se nao conseguir ler
        std::cout<<"Textura carregada: "<<key<<" ("<<tex->width()<<"x"<<tex->height()<<")\n";
        textureCache[key]=tex;
        scene.textures.push_back(tex);
        return tex.get();
    }

    void parseMaterial(std::istream& in){
        std::string name=needToken(in,"material (nome)");
        Color ka=col(in,"material"),kd=col(in,"material"),ks=col(in,"material");
        float n=num(in,"material");
        Material m(ka,kd,ks,n);

        // Resto da linha (ignora comentario '#'): [textura [repeatU [repeatV]]]
        std::string rest;
        std::getline(in,rest);
        std::istringstream ls(rest.substr(0,rest.find('#')));
        std::string path;
        if(ls>>path){
            m.texture=texture(path);
            float ru,rv;
            if(ls>>ru){
                m.repeatU=ru;
                m.repeatV=(ls>>rv)?rv:ru;          // so um numero = mesmo valor em u e v
            }
            std::string extra;
            ls.clear();
            if(ls>>extra)
                throw std::runtime_error("Cena: sobrou '"+extra+"' no material '"+name+"'");
        }
        materials[name]=m;
    }

    const Material& material(const std::string& n)const{
        auto it=materials.find(n);
        if(it==materials.end()) throw std::runtime_error("Cena: material desconhecido '"+n+"'");
        return it->second;
    }

    void add(const ObjDesc& d){
        auto p=makeShape(d.type,material(d.material));
        p->setName(d.name);
        p->setKind(d.type);
        p->setMaterialName(d.material);
        p->setTransform(d.model);           // lanca excecao se a matriz for singular
        warnOctant(*p);
        scene.objects.push_back(p);
    }

    void parseObject(std::istream& in){
        ObjDesc d;
        d.type    = needToken(in,"object (tipo)");
        d.name    = needToken(in,"object (nome)");
        d.material= needToken(in,"object (material)");
        readTransforms(in,d.model,"object "+d.name);
        add(d);
        if(currentGroup) currentGroup->push_back(d);
    }

    void parseGroup(std::istream& in){
        std::string name=needToken(in,"group (nome)");
        auto& g=groups[name];
        g.clear();
        currentGroup=&g;
        for(;;){
            std::string t=needToken(in,("group "+name).c_str());
            if(t=="endgroup") break;
            if(t=="object") parseObject(in);
            else throw std::runtime_error("Cena: dentro de 'group' so e permitido 'object' (achei '"+t+"')");
        }
        currentGroup=nullptr;
    }

    void parseInstance(std::istream& in){
        std::string gname =needToken(in,"instance (grupo)");
        std::string suffix=needToken(in,"instance (sufixo)");
        auto it=groups.find(gname);
        if(it==groups.end()) throw std::runtime_error("Cena: grupo desconhecido '"+gname+"'");

        Matrix4 extra;
        readTransforms(in,extra,"instance "+gname);

        for(ObjDesc d : it->second){            // copia
            d.name  += "_"+suffix;
            d.model  = extra*d.model;           // extras DEPOIS das originais
            add(d);
        }
    }

    void parseView(std::istream& in){
        std::string key =needToken(in,"view (tecla)");
        std::string name=needToken(in,"view (nome)");
        if(key.size()!=1)
            throw std::runtime_error("Cena: a tecla da vista '"+name+"' deve ser um unico caractere");
        View v{static_cast<char>(std::tolower(static_cast<unsigned char>(key[0]))),name,scene.camera};
        for(;;){
            std::string t=needToken(in,("view "+name).c_str());
            if(t=="endview") break;
            if(!cameraToken(t,in,v.camera))
                throw std::runtime_error("Cena: dentro de 'view' so valem camera, janela e projection (achei '"+t+"')");
        }
        scene.views.push_back(v);
    }

    void parseLight(std::istream& in){
        std::string k=needToken(in,"light (tipo)");
        if(k=="point"){
            Vector3 p=v3(in,"light point"); Color c=col(in,"light point");
            scene.lights.push_back(Light::point(p,c));
        }
        else if(k=="spot"){
            Vector3 p=v3(in,"light spot"); Vector3 d=v3(in,"light spot");
            float a=num(in,"light spot"); Color c=col(in,"light spot");
            scene.lights.push_back(Light::spot(p,d,a,c));
        }
        else if(k=="directional"){
            Vector3 d=v3(in,"light directional"); Color c=col(in,"light directional");
            scene.lights.push_back(Light::directional(d,c));
        }
        else{
            // formato antigo: light x y z r g b  (k ja e o x)
            Vector3 p;
            try{ p.x=std::stof(k); }
            catch(...){ throw std::runtime_error("Tipo de luz desconhecido: "+k); }
            p.y=num(in,"light"); p.z=num(in,"light");
            Color c=col(in,"light");
            scene.lights.push_back(Light::point(p,c));
        }
    }

    void parseLegacySphere(std::istream& in){
        Vector3 c=v3(in,"sphere"); float r=num(in,"sphere");
        Color ka=col(in,"sphere"),kd=col(in,"sphere"),ks=col(in,"sphere");
        float n=num(in,"sphere");
        auto s=std::make_shared<Sphere>(c,r,Material(ka,kd,ks,n));
        s->setName("esfera_"+std::to_string(++legacyCount));
        s->setKind("sphere");
        s->setMaterialName("(inline)");
        warnOctant(*s);
        scene.objects.push_back(s);
    }
};

} // namespace

Scene SceneLoader::loadFromFile(const std::string& f){
    std::ifstream in(f);
    if(!in) throw std::runtime_error("Nao abriu: "+f);

    Loader L;
    L.sceneDir=std::filesystem::absolute(f).parent_path();
    Scene& s=L.scene;
    std::string t;

    while(nextToken(in,t)){
        if(cameraToken(t,in,s.camera)){}
        else if(t=="view")       L.parseView(in);
        else if(t=="ambient")    s.ambientLight=col(in,"ambient");
        else if(t=="background") s.background  =col(in,"background");
        else if(t=="light") L.parseLight(in);
        else if(t=="material") L.parseMaterial(in);
        else if(t=="object")   L.parseObject(in);
        else if(t=="group")    L.parseGroup(in);
        else if(t=="instance") L.parseInstance(in);
        else if(t=="sphere")   L.parseLegacySphere(in);
        else throw std::runtime_error("Token desconhecido: "+t);
    }
    return s;
}
