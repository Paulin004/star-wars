// Star Wars - nave controlada pela cabeca, com tiro automatico.
// OpenCV: webcam, espelhamento, deteccao do rosto e desenho. SDL2: janela, teclas e som.
// Cada classe fica no seu arquivo .h; aqui ficam so a janela, a camera e o laco principal.
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <opencv2/videoio.hpp>
#include <algorithm>
#include <iostream>
#include <memory>
#include <stdexcept>
#include "Jogo.h"

using namespace std;

static string pastaDoJogo() {   // pasta do .exe: o jogo abre de qualquer lugar
    unique_ptr<char, decltype(&SDL_free)> base(SDL_GetBasePath(), SDL_free);
    return base ? base.get() : "";
}

static void mostrarErro(const string& msg) {
    cerr << msg << '\n';
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Star Wars", msg.c_str(), nullptr);
}

static int executar(bool verificar) {
    const string pasta = pastaDoJogo();
    if (verificar) { SDL_setenv("SDL_VIDEODRIVER", "dummy", 1); SDL_setenv("SDL_AUDIODRIVER", "dummy", 1); }
    if (SDL_Init(SDL_INIT_VIDEO) != 0) throw runtime_error(SDL_GetError());
    unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> janela(
        SDL_CreateWindow("Star Wars", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, cfg::largura, cfg::altura,
                         SDL_WINDOW_RESIZABLE), SDL_DestroyWindow);
    unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> render(
        janela ? SDL_CreateRenderer(janela.get(), -1, SDL_RENDERER_SOFTWARE) : nullptr, SDL_DestroyRenderer);
    unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> textura(
        render ? SDL_CreateTexture(render.get(), SDL_PIXELFORMAT_BGR24, SDL_TEXTUREACCESS_STREAMING, cfg::largura, cfg::altura) : nullptr,
        SDL_DestroyTexture);
    if (!textura) throw runtime_error(string("Erro ao criar a janela: ") + SDL_GetError());
    SDL_RenderSetLogicalSize(render.get(), cfg::largura, cfg::altura);

    Detector detector(pasta + "assets/haarcascade_frontalface_default.xml");
    Som som;
    const int sons = som.carregar(pasta + "assets/sons/");
    Jogo jogo(pasta, som);

    cv::VideoCapture camera;
    auto abrirCamera = [&] {
        if (camera.isOpened()) return true;
        if (!camera.open(0, cv::CAP_DSHOW) && !camera.open(0)) return false;
        camera.set(cv::CAP_PROP_FRAME_WIDTH, 640);
        camera.set(cv::CAP_PROP_FRAME_HEIGHT, 480);
        return true;
    };
    if (!verificar && !abrirCamera()) jogo.definirAviso("Webcam indisponivel. Feche outros apps e aperte ENTER.");

    Mat quadro, tela(cfg::altura, cfg::largura, CV_8UC3);
    Uint64 ultimo = SDL_GetTicks64();
    int quadrosVerificacao = 0;
    for (bool rodando = true; rodando;) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) rodando = false;
            if (ev.type == SDL_KEYDOWN && !ev.key.repeat) {
                const bool cameraOk = verificar || abrirCamera();
                if (!jogo.teclar(ev.key.keysym.sym, cameraOk)) rodando = false;
            }
        }
        if (!rodando) break;
        const Uint64 agora = SDL_GetTicks64();
        const double dt = clamp((agora - ultimo) / 1000.0, 0.001, 0.05);
        ultimo = agora;

        bool rosto = false;
        if (verificar) {   // quadro sintetico: um "rosto" nao e detectado, o jogo fica pausado
            quadro = Mat(480, 640, CV_8UC3, Scalar(40, 30, 30));
            rosto = detector.ler(quadro);
        } else if (jogo.precisaCamera() && camera.isOpened()) {
            if (camera.read(quadro)) rosto = detector.ler(quadro);
        }
        jogo.atualizar(dt, rosto || (verificar && quadrosVerificacao > 3), verificar ? 0.5 : detector.centro);
        jogo.desenhar(tela, detector, rosto);
        SDL_UpdateTexture(textura.get(), nullptr, tela.data, int(tela.step));
        SDL_RenderClear(render.get());
        SDL_RenderCopy(render.get(), textura.get(), nullptr, nullptr);
        SDL_RenderPresent(render.get());

        if (verificar) {   // percorre menu -> teste de deteccao -> menu -> calibrar -> jogo
            ++quadrosVerificacao;
            if (quadrosVerificacao == 2) { jogo.teclar(SDLK_DOWN, true); jogo.teclar(SDLK_RETURN, true); }
            if (quadrosVerificacao == 3) { jogo.teclar(SDLK_ESCAPE, true); jogo.teclar(SDLK_UP, true); jogo.teclar(SDLK_RETURN, true); }
            if (quadrosVerificacao == 60) {
                const bool jogando = jogo.faseAtual() == Jogo::Fase::Jogando;
                cout << "Verificacao OK: imagens, classificador, " << sons << " sons, menu, teste de deteccao, "
                          << (jogando ? "calibracao e partida renderizados.\n" : "mas a partida NAO comecou.\n");
                return jogando ? 0 : 3;
            }
        }
    }
    return 0;
}

int main(int argc, char* argv[]) {
    SDL_SetMainReady();
    int resultado = 1;
    try {
        resultado = executar(argc > 1 && string(argv[1]) == "--verificar");
    } catch (const exception& e) {
        mostrarErro(e.what());
    }
    SDL_Quit();
    return resultado;
}
