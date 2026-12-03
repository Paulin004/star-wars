#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <opencv2/imgproc.hpp>
#include <opencv2/geometry/2d.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/videoio.hpp>
#include <opencv2/xobjdetect.hpp>
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

constexpr int W=960, H=540, naveY=478;
using cv::Mat;
using cv::Rect;
using cv::Point;
using cv::Scalar;
using std::vector;

// Adaptacao de detectAndDraw de facedetect_simple.cpp, fornecido pelo professor.
class Detector {
    cv::CascadeClassifier cascade;
public:
    Mat previa;
    double centro=0.5;
    Detector() {
        if (!cascade.load("assets/haarcascade_frontalface_default.xml"))
            throw std::runtime_error("Classificador facial ausente.");
    }
    bool ler(const Mat& frame) {
        if (frame.empty()) { previa.release(); return false; }
        cv::resize(frame, previa, {}, 0.5, 0.5, cv::INTER_LINEAR_EXACT);
        cv::flip(previa, previa, 1);
        Mat cinza, equalizada;
        cv::cvtColor(previa, cinza, cv::COLOR_BGR2GRAY);
        cv::equalizeHist(cinza, equalizada);
        vector<Rect> faces;
        cascade.detectMultiScale(equalizada, faces, 1.3, 2, cv::CASCADE_SCALE_IMAGE, {40,40});
        if (faces.empty()) return false;
        Rect r=*std::max_element(faces.begin(),faces.end(),[](Rect a,Rect b){return a.area()<b.area();});
        centro=(r.x+r.width*0.5)/previa.cols;
        cv::rectangle(previa,r,{210,210,95},1);
        return true;
    }
};

class Sprite {
    Mat pixels;
public:
    Sprite(const std::string& nome,int limite) {
        Mat png=cv::imread("assets/"+nome+".png",cv::IMREAD_UNCHANGED);
        if (png.empty() || png.channels()!=4) throw std::runtime_error("PNG transparente ausente: "+nome);
        Mat alpha;
        cv::extractChannel(png,alpha,3);
        Rect area=cv::boundingRect(alpha>96);
        if (area.empty()) throw std::runtime_error("Sprite vazio: "+nome);
        double escala=double(limite)/std::max(area.width,area.height);
        cv::resize(png(area),pixels,{},escala,escala,cv::INTER_AREA);
    }
    Rect caixa(Point p) const {return {p.x-pixels.cols/2,p.y-pixels.rows/2,pixels.cols,pixels.rows};}
    bool toca(Point p,const Rect& alvo) const {
        Rect base=caixa(p), comum=base & alvo;
        for(int y=comum.y;y<comum.br().y;y++)
            for(int x=comum.x;x<comum.br().x;x++)
                if(pixels.at<cv::Vec4b>(y-base.y,x-base.x)[3]>120) return true;
        return false;
    }
    bool tocaNave(Point p,const Sprite& nave,Point n) const {
        Rect comum=caixa(p)&nave.caixa(n);
        for(int y=comum.y;y<comum.br().y;y++)
            for(int x=comum.x;x<comum.br().x;x++){
                Rect pixel(x,y,1,1);
                if(toca(p,pixel) && nave.toca(n,pixel)) return true;
            }
        return false;
    }
    void desenhar(Mat& tela,Point p) const {
        Rect base=caixa(p), visivel=base & Rect(0,0,tela.cols,tela.rows);
        for(int y=visivel.y;y<visivel.br().y;y++){
            auto* dst=tela.ptr<cv::Vec3b>(y);
            auto* src=pixels.ptr<cv::Vec4b>(y-base.y);
            for(int x=visivel.x;x<visivel.br().x;x++){
                auto s=src[x-base.x];
                for(int c=0;c<3;c++) dst[x][c]=(s[c]*s[3]+dst[x][c]*(255-s[3]))/255;
            }
        }
    }
};
struct Rocha {int x; double y; int tipo;};
struct Laser {int x; double y;};
struct Mundo {
    Sprite nave{"nave",66}, rochas[2]={{"asteroide1",70},{"asteroide2",86}};
    Mat fundo;
    Mundo(){
        Mat original=cv::imread("assets/ceu.png");
        if(original.empty()) throw std::runtime_error("Fundo ausente.");
        cv::resize(original,fundo,{W,H});
    }
};
class Partida {
    std::mt19937 rng{std::random_device{}()};
    double proxima=1, recarga=0;
public:
    double x=W/2;
    int pontos=0;
    bool perdeu=false;
    vector<Rocha> pedras;
    vector<Laser> tiros;
    void avancar(double dt,double alvo,const Mundo& mundo){
        x+=(std::clamp(alvo,36.,W-36.)-x)*(1-std::exp(-14*dt));
        recarga-=dt;
        if(recarga<=0){tiros.push_back({int(x),naveY-35.});recarga+=.20;}
        proxima-=dt;
        if(proxima<=0){
            pedras.push_back({std::uniform_int_distribution<int>(45,W-45)(rng),-42.,int(rng()%2)});
            proxima=std::max(.48,1.04-pontos*.014);
        }
        for(auto& t:tiros) t.y-=610*dt;
        for(auto it=pedras.begin();it!=pedras.end();){
            it->y+=(135+std::min(pontos*5,135))*dt;
            Point p(it->x,int(it->y));
            const auto& sprite=mundo.rochas[it->tipo];
            auto hit=std::find_if(tiros.begin(),tiros.end(),[&](const Laser& t){
                return sprite.toca(p,{t.x-2,int(t.y)-11,5,22});
            });
            if(hit!=tiros.end()){tiros.erase(hit);it=pedras.erase(it);++pontos;continue;}
            if(sprite.tocaNave(p,mundo.nave,{int(x),naveY})){perdeu=true;return;}
            if(it->y>H+50) it=pedras.erase(it); else ++it;
        }
        tiros.erase(std::remove_if(tiros.begin(),tiros.end(),[](Laser t){return t.y < -12;}),tiros.end());
    }
};
class Recorde {
public:
    int valor=0;
    Recorde(){std::ifstream("recorde.txt")>>valor;}
    void salvar(int pontos){
        std::ofstream arquivo("recorde.tmp");
        arquivo<<pontos; arquivo.close();
        if(!arquivo || !MoveFileExA("recorde.tmp","recorde.txt",MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Nao foi possivel salvar o recorde na pasta do jogo.");
        valor=pontos;
    }
};
void texto(Mat& tela,const std::string& s,int x,int y,double tamanho=.63,Scalar cor={246,244,239}){
    cv::putText(tela,s,{x,y},cv::FONT_HERSHEY_DUPLEX,tamanho,cor,tamanho>1?2:1,cv::LINE_AA);
}
enum class Fase {Menu,Calibrar,Jogo,Fim};
int executar(bool teste){
    Mundo mundo;
    Detector detector;
    Partida partida;
    if(teste){
        partida.pedras.push_back({480,220,0});partida.tiros.push_back({480,220});
        partida.avancar(.001,480,mundo);
        if(partida.pontos!=1 || !partida.pedras.empty() || partida.tiros.size()!=1) return 2;
        partida.pedras.push_back({480,naveY,1});partida.avancar(.001,480,mundo);
        if(!partida.perdeu) return 3;
        Partida movimento;
        movimento.avancar(.02,800,mundo);
        if(movimento.x<=480 || movimento.tiros.size()!=1) return 4;
        for(int i=0;i<11;i++) movimento.avancar(.02,800,mundo);
        if(movimento.tiros.size()!=2 || movimento.tiros.back().x<=movimento.tiros.front().x) return 5;
        std::cout<<"OK: quatro PNGs, classificador, controle horizontal, laser, ponto e colisao.\n";return 0;
    }
    SDL_SetMainReady();
    if(SDL_Init(SDL_INIT_VIDEO)!=0) throw std::runtime_error(SDL_GetError());
    SDL_Window* janela=SDL_CreateWindow("Star Wise",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W,H,SDL_WINDOW_RESIZABLE);
    SDL_Renderer* render=janela?SDL_CreateRenderer(janela,-1,0):nullptr;
    SDL_Texture* textura=render?SDL_CreateTexture(render,SDL_PIXELFORMAT_BGR24,SDL_TEXTUREACCESS_STREAMING,W,H):nullptr;
    if(!textura) throw std::runtime_error(SDL_GetError());
    SDL_RenderSetLogicalSize(render,W,H);
    Recorde recorde;
    cv::VideoCapture camera;
    Fase fase=Fase::Menu;
    double neutro=.5, centros=0;
    int amostras=0;
    bool rodar=true,novo=false;
    std::string aviso;
    auto ultimo=SDL_GetTicks64();
    while(rodar){
        bool entrar=false;
        SDL_Event ev;
        while(SDL_PollEvent(&ev)){
            if(ev.type==SDL_QUIT) rodar=false;
            if(ev.type==SDL_KEYDOWN && !ev.key.repeat){
                auto k=ev.key.keysym.sym;
                if(k==SDLK_ESCAPE){if(fase==Fase::Menu) rodar=false; else {fase=Fase::Menu;camera.release();detector.previa.release();aviso.clear();}}
                if(k==SDLK_RETURN || k==SDLK_SPACE) entrar=true;
            }
        }
        if(!rodar) break;
        auto agora=SDL_GetTicks64();
        double dt=std::clamp((agora-ultimo)/1000.,.001,.05); ultimo=agora;
        Mat imagem;
        bool rosto=false;
        if(fase!=Fase::Menu && fase!=Fase::Fim){
            camera.read(imagem); rosto=detector.ler(imagem);
        }
        if(fase==Fase::Menu && entrar){
            if(camera.open(0,cv::CAP_DSHOW) || camera.open(0)){
                camera.set(cv::CAP_PROP_FRAME_WIDTH,640);camera.set(cv::CAP_PROP_FRAME_HEIGHT,480);
                fase=Fase::Calibrar; amostras=0;centros=0;aviso.clear();
            }else aviso="Webcam indisponivel. Feche outros apps e tente de novo.";
        }else if(fase==Fase::Calibrar){
            if(rosto){centros+=detector.centro;++amostras;}
            else {amostras=0;centros=0;}
            if(amostras>=20){
                neutro=centros/amostras;
                partida=Partida();
                fase=Fase::Jogo;
                novo=false;
            }
        }else if(fase==Fase::Jogo && rosto){
            int antes=partida.pontos;
            partida.avancar(dt,W*(.5+(detector.centro-neutro)*2.4),mundo);
            if(partida.pontos>antes){
                PlaySoundA("assets/acerto.wav",nullptr,SND_FILENAME|SND_ASYNC|SND_NODEFAULT);
                if(partida.pontos>recorde.valor){recorde.salvar(partida.pontos);novo=true;}
            }
            if(partida.perdeu){fase=Fase::Fim;camera.release();detector.previa.release();}
        }else if(fase==Fase::Fim && entrar){fase=Fase::Menu;aviso.clear();}
        Mat tela=mundo.fundo.clone();
        for(const Rocha& p:partida.pedras) if(fase==Fase::Jogo || fase==Fase::Fim)
            mundo.rochas[p.tipo].desenhar(tela,{p.x,int(p.y)});
        if(fase==Fase::Jogo) for(Laser t:partida.tiros){
            cv::line(tela,{t.x,int(t.y)-11},{t.x,int(t.y)+11},{210,195,55},5,cv::LINE_AA);
            cv::line(tela,{t.x,int(t.y)-10},{t.x,int(t.y)+10},{255,255,255},2,cv::LINE_AA);
        }
        mundo.nave.desenhar(tela,{fase==Fase::Jogo || fase==Fase::Fim?int(partida.x):W/2,naveY});
        texto(tela,"STAR WISE",28,41,.78);
        texto(tela,"RECORDE  "+std::to_string(recorde.valor),28,70,.52,{235,202,150});
        if(fase==Fase::Jogo || fase==Fase::Fim){
            texto(tela,"PONTOS  "+std::to_string(partida.pontos),394,44,.85);
            if(novo) texto(tela,"NOVO RECORDE",399,68,.48,{90,215,255});
        }
        if(!detector.previa.empty() && fase!=Fase::Menu){
            Rect painel(W-171,14,156,117); cv::resize(detector.previa,tela(painel),painel.size());
        }
        if(fase!=Fase::Jogo || !rosto){
            Rect caixa(113,167,734,203);
            Mat painel=tela(caixa); cv::addWeighted(painel,.22,Mat(painel.size(),painel.type(),Scalar(35,22,23)),.78,0,painel);
            if(fase==Fase::Menu){
                texto(tela,"STAR WISE",153,233,1.55);
                texto(tela,"Mova a cabeca para desviar. O laser dispara sozinho.",155,283);
                texto(tela,"ENTER  jogar com webcam        ESC  sair",155,330,.61,{255,225,139});
                if(!aviso.empty()) texto(tela,aviso,154,356,.50);
            }else if(fase==Fase::Fim){
                texto(tela,"Fim de partida",153,243,1.2);
                texto(tela,"Asteroides destruidos: "+std::to_string(partida.pontos),155,289);
                texto(tela,"ENTER  voltar ao menu",155,332);
            }else if(fase==Fase::Calibrar){
                texto(tela,"Calibrar controle",151,232,1.1);
                texto(tela,"Olhe para a camera, com a cabeca ao centro.",155,280);
                texto(tela,rosto?"Ajustando o centro...":"Centralize o rosto na previa da webcam.",155,326,.58);
            }else{
                texto(tela,"Partida pausada",155,248,1.05);
                texto(tela,"Volte ao campo da webcam para continuar.",155,308);
            }
        }
        SDL_UpdateTexture(textura,nullptr,tela.data,int(tela.step));SDL_RenderClear(render);
        SDL_RenderCopy(render,textura,nullptr,nullptr);SDL_RenderPresent(render);SDL_Delay(8);
    }
    SDL_DestroyTexture(textura);SDL_DestroyRenderer(render);SDL_DestroyWindow(janela);SDL_Quit();return 0;
}
int main(int argc,char** argv){
    try{return executar(argc>1 && std::string(argv[1])=="--testar");}
    catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}


