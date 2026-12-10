// ============================================================================
// Arquivo: Janela.h
// O que e: a janela do jogo (SDL2). Faz o papel do cv::imshow do professor:
//          recebe a imagem pronta (cv::Mat desenhada com OpenCV) e mostra na tela.
// Por que SDL: alem da janela, o SDL le o teclado sem travar e toca os sons.
// Qualidade: a imagem e ampliada com suavizacao quando a janela cresce, e o
//            Windows nao borra a janela quando o zoom do sistema e 125%/150%.
// ============================================================================
#pragma once
#include <memory>
#include <stdexcept>
#include <string>
#include <SDL2/SDL.h>
#include <opencv2/core.hpp>
#include "Config.h"

using namespace std;

class Janela {
    unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> janela{nullptr, SDL_DestroyWindow};
    unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> render{nullptr, SDL_DestroyRenderer};
    unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> textura{nullptr, SDL_DestroyTexture};

public:
    // Construtor: cria a janela (1280x720, redimensionavel), o "renderizador" e uma textura
    // do tamanho da imagem do jogo (960x540). semTela = true no autoteste (nada aparece).
    explicit Janela(bool semTela) {
        if (semTela) { SDL_setenv("SDL_VIDEODRIVER", "dummy", 1); SDL_setenv("SDL_AUDIODRIVER", "dummy", 1); }
        SDL_SetHint("SDL_WINDOWS_DPI_AWARENESS", "permonitorv2");   // o Windows nao borra a janela
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "best");         // ampliacao suave
        if (SDL_Init(SDL_INIT_VIDEO) != 0) throw runtime_error(SDL_GetError());
        janela.reset(SDL_CreateWindow("Star Wars", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                      cfg::largura * 4 / 3, cfg::altura * 4 / 3, SDL_WINDOW_RESIZABLE));
        // Renderizador pela placa de video; se nao der, pelo processador (software).
        if (janela) render.reset(SDL_CreateRenderer(janela.get(), -1, SDL_RENDERER_ACCELERATED));
        if (janela && !render) render.reset(SDL_CreateRenderer(janela.get(), -1, SDL_RENDERER_SOFTWARE));
        if (render)
            textura.reset(SDL_CreateTexture(render.get(), SDL_PIXELFORMAT_BGR24, SDL_TEXTUREACCESS_STREAMING,
                                            cfg::largura, cfg::altura));
        if (!textura) throw runtime_error(string("Erro ao criar a janela: ") + SDL_GetError());
        SDL_RenderSetLogicalSize(render.get(), cfg::largura, cfg::altura);   // mantem a proporcao 16:9
        SDL_SetTextureScaleMode(textura.get(), SDL_ScaleModeBest);
        SDL_StartTextInput();   // liga a digitacao de texto (nome no top 3)
    }

    // mostrar(): copia a imagem do OpenCV (BGR) para a janela. E o "imshow" do jogo.
    void mostrar(const cv::Mat& tela) {
        SDL_UpdateTexture(textura.get(), nullptr, tela.data, int(tela.step));
        SDL_RenderClear(render.get());
        SDL_RenderCopy(render.get(), textura.get(), nullptr, nullptr);
        SDL_RenderPresent(render.get());
    }

    // alternarTelaCheia(): F11 liga/desliga a tela cheia (bom para o projetor).
    void alternarTelaCheia() {
        const bool cheia = SDL_GetWindowFlags(janela.get()) & SDL_WINDOW_FULLSCREEN_DESKTOP;
        SDL_SetWindowFullscreen(janela.get(), cheia ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
    }
};
