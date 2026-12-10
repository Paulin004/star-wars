// ============================================================================
// Arquivo: main.cpp
// BASE facedetect: o laco principal segue o main do professor:
// Classes usadas (pasta classes/): Janela (SDL), Camera e Detector (OpenCV), Som, Jogo.
// ============================================================================
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <algorithm>
#include <iostream>
#include <memory>
#include <stdexcept>
#include "../classes/Camera.h"
#include "../classes/Janela.h"
#include "../classes/Jogo.h"

using namespace std;

// ---------------------------------------------------------------------------
// Funcoes auxiliares
// ---------------------------------------------------------------------------

// pastaDoJogo(): pasta do .exe. Assim o jogo acha assets/ e ranking.txt mesmo se for aberto de outro lugar.
static string pastaDoJogo() {
    unique_ptr<char, decltype(&SDL_free)> base(SDL_GetBasePath(), SDL_free);
    return base ? base.get() : "";
}

// mostrarErro(): mostra um erro no terminal e numa janelinha (ex.: imagem faltando).
static void mostrarErro(const string& msg) {
    cerr << msg << '\n';
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Star Wars", msg.c_str(), nullptr);
}

// lerTeclas(): trata o teclado (no professor: waitKey). Retorna false quando o jogador quer sair.
//   F11 = tela cheia, C = trocar camera (menu e teste), letras = nome no top 3,
//   o resto (setas, Enter, Esc, P) vai para o Jogo.
static bool lerTeclas(Janela& janela, Camera& camera, Jogo& jogo) {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) return false;                              // fechou a janela
        if (ev.type == SDL_TEXTINPUT) jogo.digitar(ev.text.text);          // letras do nome
        if (ev.type != SDL_KEYDOWN || ev.key.repeat) continue;
        const SDL_Keycode tecla = ev.key.keysym.sym;
        if (tecla == SDLK_F11) janela.alternarTelaCheia();
        else if (tecla == SDLK_c && jogo.podeTrocarCamera()) jogo.definirCamera(camera.trocar());
        else if (!jogo.teclar(tecla, camera.abrir())) return false;        // Esc no menu ou "Sair"
    }
    return true;
}

// tempoDoQuadro(): dt = segundos desde o quadro anterior. Todo movimento e "velocidade * dt",
// entao o jogo anda na mesma velocidade em qualquer computador, rapido ou lento.
static double tempoDoQuadro(Uint64& ultimo) {
    const Uint64 agora = SDL_GetTicks64();
    const double dt = clamp((agora - ultimo) / 1000.0, 0.001, 0.05);
    ultimo = agora;
    return dt;
}

// ---------------------------------------------------------------------------
// Jogo de verdade
// ---------------------------------------------------------------------------
static int jogar() {
    // 1) Preparacao (no professor: cascade.load e capture.open)
    const string pasta = pastaDoJogo();
    Janela janela(false);
    Detector detector(pasta + "assets/haarcascade_frontalface_default.xml");   // OpenCV: classificador Haar
    Som som;
    som.carregar(pasta + "assets/sons/");
    Jogo jogo(pasta, som);
    Camera camera;                                                              // OpenCV: webcam
    if (!camera.abrir()) jogo.definirAviso("Webcam indisponivel. Feche outros apps e aperte ENTER.");

    Mat quadro, tela(cfg::altura, cfg::largura, CV_8UC3);
    Uint64 ultimo = SDL_GetTicks64();

    // 2) LACO PRINCIPAL: cada volta e um quadro (~30 por segundo). So termina quando o jogador sai.
    while (lerTeclas(janela, camera, jogo)) {                            // a) teclas          (waitKey)
        bool rosto = false;
        if (jogo.precisaCamera() && camera.ler(quadro))                  // b) foto da webcam  (capture >> frame)
            rosto = detector.ler(quadro);                                // c) acha o rosto    (detectAndDraw)
        jogo.atualizar(tempoDoQuadro(ultimo), rosto, detector.centro);   // d) regras do jogo
        jogo.desenhar(tela, detector, rosto);                            // e) desenha com OpenCV
        janela.mostrar(tela);                                            // f) mostra          (imshow)
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Autoteste ("StarWars.exe --verificar"): roda sem webcam e sem janela, aperta as
// teclas sozinho (menu -> como jogar -> teste -> jogar -> pausa) e confere as fases.
// ---------------------------------------------------------------------------
static int autoteste() {
    const string pasta = pastaDoJogo();
    Janela janela(true);
    Detector detector(pasta + "assets/haarcascade_frontalface_default.xml");
    Som som;
    const int sons = som.carregar(pasta + "assets/sons/");
    Jogo jogo(pasta, som);
    Mat quadro(480, 640, CV_8UC3, Scalar(40, 30, 30)), tela(cfg::altura, cfg::largura, CV_8UC3);
    bool comoJogarOk = false, pausaOk = false;

    for (int n = 1; n <= 60; ++n) {
        detector.ler(quadro);                     // passa pelo detector com uma imagem sem rosto
        jogo.atualizar(0.03, n > 3, 0.5);         // depois do 3o quadro "finge" um rosto no meio
        jogo.desenhar(tela, detector, false);
        janela.mostrar(tela);
        switch (n) {
            case 1: jogo.teclar(SDLK_DOWN, true); jogo.teclar(SDLK_RETURN, true); break;   // Como jogar
            case 2:
                comoJogarOk = jogo.faseAtual() == Jogo::Fase::ComoJogar;
                jogo.teclar(SDLK_ESCAPE, true); jogo.teclar(SDLK_DOWN, true); jogo.teclar(SDLK_RETURN, true);   // Testar
                break;
            case 3:   // volta ao menu e escolhe Jogar
                jogo.teclar(SDLK_ESCAPE, true); jogo.teclar(SDLK_UP, true); jogo.teclar(SDLK_UP, true); jogo.teclar(SDLK_RETURN, true);
                break;
            case 40: jogo.teclar(SDLK_p, true); break;                                       // pausa
            case 42: pausaOk = jogo.faseAtual() == Jogo::Fase::Pausado; jogo.teclar(SDLK_p, true); break;
            default: break;
        }
    }
    const bool ok = jogo.faseAtual() == Jogo::Fase::Jogando && pausaOk && comoJogarOk;
    cout << "Verificacao OK: imagens, Terra, classificador" << (detector.temPerfil() ? " (frente + perfil), " : " (so frente, SEM perfil), ")
         << sons << " sons, menu, como jogar, teste de deteccao, "
         << (ok ? "calibracao, pausa e partida renderizados.\n" : "mas a partida ou a pausa NAO funcionou.\n");
    return ok ? 0 : 3;
}

// main(): roda o jogo; "StarWars.exe --verificar" roda o autoteste.
int main(int argc, char* argv[]) {
    SDL_SetMainReady();
    int resultado = 1;
    try {
        const bool verificar = argc > 1 && string(argv[1]) == "--verificar";
        resultado = verificar ? autoteste() : jogar();
    } catch (const exception& e) {
        mostrarErro(e.what());
    }
    SDL_Quit();
    return resultado;
}
