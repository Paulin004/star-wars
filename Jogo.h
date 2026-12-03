// Star Wars - fases do jogo (menu, teste, calibrar, jogando, fim), teclas e desenho das telas.
#pragma once
#include <algorithm>
#include <optional>
#include <string>
#include <SDL2/SDL.h>
#include <opencv2/imgcodecs.hpp>
#include "Desenho.h"
#include "Detector.h"
#include "Partida.h"
#include "Recorde.h"
#include "Som.h"
#include "Sprite.h"

using namespace std;

class Jogo {
public:
    enum class Fase { Menu, TesteCamera, Calibrar, Jogando, Explodindo, Fim };
private:
    const string pasta;
    Mat fundo;
    Sprite nave, rocha, rochaZigue, rochaResistente;
    Sprite iconeReto, iconeZigue, iconeResistente;   // versoes pequenas para a legenda do menu
    Recorde recorde;
    Som& som;
    optional<Partida> partida;
    Fase fase = Fase::Menu;
    int opcao = 0;
    double neutro = 0.5, somaCentros = 0;
    int amostras = 0;
    bool novoRecorde = false;
    double tempoFase = 0;
    double menorX = 1, maiorX = 0;   // area percorrida no teste de deteccao
    string aviso;

    static Mat corResistente() {   // matriz BGR -> BGR que deixa o asteroide alaranjado
        static const float m[9] = {0.25f, 0.10f, 0.00f,
                                   0.00f, 0.55f, 0.25f,
                                   0.00f, 0.10f, 1.05f};
        return Mat(3, 3, CV_32F, const_cast<float*>(m)).clone();
    }
    void mudar(Fase f) { fase = f; tempoFase = 0; }

public:
    Jogo(const string& p, Som& s)
        : pasta(p),
          nave(p + "assets/nave.png", 66),
          rocha(p + "assets/asteroide1.png", 70),
          rochaZigue(p + "assets/asteroide2.png", 86),
          rochaResistente(p + "assets/asteroide1.png", 112, corResistente()),
          iconeReto(p + "assets/asteroide1.png", 38),
          iconeZigue(p + "assets/asteroide2.png", 46),
          iconeResistente(p + "assets/asteroide1.png", 46, corResistente()),
          recorde(p + "recorde.txt"),
          som(s) {
        Mat original = cv::imread(p + "assets/ceu.png");
        if (original.empty()) throw runtime_error("Fundo ausente: assets/ceu.png");
        cv::resize(original, fundo, cv::Size(cfg::largura, cfg::altura));
    }

    Fase faseAtual() const { return fase; }
    bool precisaCamera() const { return fase != Fase::Fim && fase != Fase::Explodindo; }
    void definirAviso(const string& a) { aviso = a; }

    Partida novaPartida() const { return Partida(nave.mascara, rocha.mascara, rochaZigue.mascara, rochaResistente.mascara); }

    // Teclas do menu (setas, Enter, Esc). Retorna false para sair. 'cameraOk' diz se a webcam esta aberta.
    bool teclar(SDL_Keycode tecla, bool cameraOk) {
        const bool confirmar = tecla == SDLK_RETURN || tecla == SDLK_KP_ENTER || tecla == SDLK_SPACE;
        if (fase == Fase::Menu) {
            if (tecla == SDLK_UP || tecla == SDLK_w) opcao = (opcao + 2) % 3;
            if (tecla == SDLK_DOWN || tecla == SDLK_s) opcao = (opcao + 1) % 3;
            if (tecla == SDLK_ESCAPE) return false;
            if (confirmar) {
                if (opcao == 2) return false;
                if (!cameraOk) { aviso = "Webcam indisponivel. Feche outros apps e tente de novo."; return true; }
                aviso.clear();
                if (opcao == 0) { amostras = 0; somaCentros = 0; mudar(Fase::Calibrar); }
                else { menorX = 1; maiorX = 0; mudar(Fase::TesteCamera); }
            }
        } else if (fase == Fase::Fim) {
            if (confirmar) { amostras = 0; somaCentros = 0; mudar(Fase::Calibrar); }
            if (tecla == SDLK_ESCAPE) mudar(Fase::Menu);
        } else if (tecla == SDLK_ESCAPE) {
            mudar(Fase::Menu);
        }
        return true;
    }

    void atualizar(double dt, bool rostoVisivel, double centro) {
        tempoFase += dt;
        switch (fase) {
            case Fase::TesteCamera:
                if (rostoVisivel) { menorX = min(menorX, centro); maiorX = max(maiorX, centro); }
                break;
            case Fase::Calibrar:   // 20 leituras seguidas com o rosto definem o centro da cabeca
                if (rostoVisivel) { somaCentros += centro; ++amostras; }
                else { amostras = 0; somaCentros = 0; }
                if (amostras >= 20) {
                    neutro = somaCentros / amostras;
                    partida = novaPartida();
                    novoRecorde = false;
                    mudar(Fase::Jogando);
                }
                break;
            case Fase::Jogando: {
                if (!rostoVisivel) break;   // sem rosto: partida pausada
                const double alvo = cfg::largura * (0.5 + (centro - neutro) * 2.4);
                const int antes = partida->pontos;
                const Eventos ev = partida->avancar(dt, alvo);
                if (ev.destruidos) som.tocar("explosao");
                else if (ev.acertosResistente) som.tocar("acerto");
                if (partida->pontos > antes && recorde.atualizar(partida->pontos) && !novoRecorde) {
                    novoRecorde = true;
                    som.tocar("recorde", false);
                }
                if (ev.bateu) { som.tocar("fim"); mudar(Fase::Explodindo); }
                break;
            }
            case Fase::Explodindo:
                partida->avancarExplosoes(dt);
                if (tempoFase > 1.2) mudar(Fase::Fim);
                break;
            default: break;
        }
    }

    // ---------------- desenho
    void desenharExplosao(Mat& tela, const Explosao& e) const {
        const double t = e.tempo / 0.6;
        const int raio = int((12 + 55 * t) * e.escala);
        const int borda = int(raio * 0.6) + 8;
        const Rect area = Rect(int(e.x) - raio - borda, int(e.y) - raio - borda, 2 * (raio + borda), 2 * (raio + borda)) & Rect(0, 0, tela.cols, tela.rows);
        if (area.empty()) return;
        Mat roi = tela(area), camada = roi.clone();
        const Point c(int(e.x) - area.x, int(e.y) - area.y);
        cv::circle(camada, c, int(raio * 0.75), Scalar(40, 120, 255), cv::FILLED, cv::LINE_AA);     // fogo laranja
        cv::circle(camada, c, int(raio * 0.45 * (1 - t) + 2), Scalar(170, 245, 255), cv::FILLED, cv::LINE_AA);  // nucleo claro
        cv::circle(camada, c, raio, Scalar(80, 170, 255), 2, cv::LINE_AA);                          // onda de choque
        for (int k = 0; k < 12; ++k) {   // pedacos voando
            const double ang = k * 0.5236 + e.x * 0.01;
            const double dist = raio * (1.0 + 0.25 * (k % 3));
            const Point pedaco = c + Point(int(cos(ang) * dist), int(sin(ang) * dist));
            cv::circle(camada, pedaco, max(1, int(4 * (1 - t) * e.escala)), Scalar(150, 110, 190), cv::FILLED, cv::LINE_AA);
        }
        cv::addWeighted(camada, 1 - t, roi, t, 0, roi);
    }

    void desenharPartida(Mat& tela) const {
        if (!partida) return;
        for (const Asteroide& a : partida->asteroides) {
            const Sprite& s = a.tipo == TipoAsteroide::Reto ? rocha : a.tipo == TipoAsteroide::ZigueZague ? rochaZigue : rochaResistente;
            s.desenhar(tela, Point(int(a.x), int(a.y)), a.piscar > 0 ? 0.6 : 0);
            if (a.tipo == TipoAsteroide::Resistente)   // vida restante
                for (int i = 0; i < 3; ++i)
                    cv::circle(tela, Point(int(a.x) - 14 + i * 14, int(a.y) - s.mascara.altura / 2 - 8), 4,
                               i < a.vida ? amarelo : cinza, i < a.vida ? cv::FILLED : 1, cv::LINE_AA);
        }
        if (fase == Fase::Jogando)
            for (const Laser& t : partida->tiros) {
                cv::line(tela, Point(int(t.x), int(t.y) - 11), Point(int(t.x), int(t.y) + 11), Scalar(210, 195, 55), 5, cv::LINE_AA);
                cv::line(tela, Point(int(t.x), int(t.y) - 10), Point(int(t.x), int(t.y) + 10), Scalar(255, 255, 255), 2, cv::LINE_AA);
            }
        for (const Explosao& e : partida->explosoes) desenharExplosao(tela, e);
    }

    void desenhar(Mat& tela, const Detector& detector, bool rostoVisivel) const {
        if (fase == Fase::TesteCamera) { desenharTeste(tela, detector, rostoVisivel); return; }
        fundo.copyTo(tela);
        const bool emPartida = fase == Fase::Jogando || fase == Fase::Explodindo || fase == Fase::Fim;
        if (emPartida) desenharPartida(tela);
        if (fase != Fase::Explodindo && fase != Fase::Fim)
            nave.desenhar(tela, Point(emPartida ? int(partida->naveX) : cfg::largura / 2, cfg::naveY));

        texto(tela, "STAR WARS", Point(28, 41), 0.78);
        texto(tela, "RECORDE  " + to_string(recorde.valor()), Point(28, 70), 0.52, laranja);
        if (emPartida) {
            texto(tela, "PONTOS  " + to_string(partida->pontos), Point(cfg::largura / 2, 44), 0.85, branco, true);
            texto(tela, "TEMPO  " + relogio(partida->tempo), Point(28, 96), 0.52, laranja);
            if (novoRecorde) texto(tela, "NOVO RECORDE", Point(cfg::largura / 2, 68), 0.48, amarelo, true);
        }
        if (!detector.previa.empty() && fase != Fase::Fim) {
            const Rect quadro(cfg::largura - 171, 14, 156, 117);
            cv::resize(detector.previa, tela(quadro), quadro.size());
            cv::rectangle(tela, quadro, rostoVisivel ? verde : vermelho, 1);
        }
        switch (fase) {
            case Fase::Menu: desenharMenu(tela); break;
            case Fase::Calibrar:
                painel(tela, Rect(180, 190, 600, 150));
                texto(tela, "Calibrar controle", Point(cfg::largura / 2, 238), 1.05, branco, true);
                texto(tela, "Olhe para a camera com a cabeca no centro.", Point(cfg::largura / 2, 280), 0.6, branco, true);
                texto(tela, rostoVisivel ? "Ajustando o centro... " + to_string(amostras * 5) + "%"
                                         : "Centralize o rosto na previa da webcam.", Point(cfg::largura / 2, 316), 0.56, azulClaro, true);
                break;
            case Fase::Jogando:
                if (!rostoVisivel) {
                    painel(tela, Rect(230, 200, 500, 110));
                    texto(tela, "Partida pausada", Point(cfg::largura / 2, 245), 1.0, branco, true);
                    texto(tela, "Volte para a frente da camera.", Point(cfg::largura / 2, 285), 0.6, azulClaro, true);
                }
                break;
            case Fase::Fim: desenharFim(tela); break;
            default: break;
        }
    }

    void desenharMenu(Mat& tela) const {
        painel(tela, Rect(110, 110, 740, 330));
        texto(tela, "STAR WARS", Point(cfg::largura / 2, 165), 1.5, branco, true);
        texto(tela, "Mova a cabeca para os lados. A nave atira sozinha.", Point(cfg::largura / 2, 200), 0.58, azulClaro, true);
        const char* nomes[3] = {"Jogar", "Testar deteccao", "Sair"};
        for (int i = 0; i < 3; ++i) {
            const Rect r(160, 222 + i * 46, 250, 36);
            cv::rectangle(tela, r, i == opcao ? amarelo : Scalar(110, 90, 80), i == opcao ? 2 : 1);
            texto(tela, nomes[i], Point(r.x + r.width / 2, r.y + 25), 0.68, i == opcao ? amarelo : branco, true);
        }
        // Legenda dos asteroides
        texto(tela, "Asteroides:", Point(470, 240), 0.55, laranja);
        iconeReto.desenhar(tela, Point(495, 272), 0);
        texto(tela, "Reto: 1 ponto", Point(530, 278), 0.52);
        iconeZigue.desenhar(tela, Point(495, 322), 0);
        texto(tela, "Zigue-zague: 2 pontos", Point(530, 328), 0.52);
        iconeResistente.desenhar(tela, Point(495, 374), 0);
        texto(tela, "Resistente (3 tiros): 3 pontos", Point(530, 380), 0.52);
        texto(tela, "Setas: escolher   ENTER: confirmar   ESC: sair", Point(cfg::largura / 2, 430), 0.5, azulClaro, true);
        if (!aviso.empty()) texto(tela, aviso, Point(cfg::largura / 2, 470), 0.55, vermelho, true);
    }

    void desenharFim(Mat& tela) const {
        painel(tela, Rect(230, 150, 500, 250));
        texto(tela, "Fim de partida", Point(cfg::largura / 2, 200), 1.2, branco, true);
        texto(tela, "Pontos: " + to_string(partida->pontos) + "     Tempo: " + relogio(partida->tempo),
              Point(cfg::largura / 2, 248), 0.7, branco, true);
        texto(tela, "Recorde: " + to_string(recorde.valor()), Point(cfg::largura / 2, 284), 0.65, laranja, true);
        if (novoRecorde) texto(tela, "NOVO RECORDE!", Point(cfg::largura / 2, 322), 0.8, amarelo, true);
        texto(tela, "ENTER  jogar de novo      ESC  menu", Point(cfg::largura / 2, 370), 0.6, azulClaro, true);
    }

    void desenharTeste(Mat& tela, const Detector& detector, bool rostoVisivel) const {
        tela.setTo(Scalar(20, 12, 12));
        const Rect video(120, 0, 720, 540);   // 4:3 centralizado
        if (!detector.previa.empty()) cv::resize(detector.previa, tela(video), video.size());
        const double cobertura = maiorX >= menorX ? (maiorX - menorX) * 100 : 0;
        if (maiorX >= menorX)
            cv::rectangle(tela, Rect(video.x + int(menorX * video.width), 515, max(2, int((maiorX - menorX) * video.width)), 8), verde, cv::FILLED);
        painel(tela, Rect(130, 10, 700, 92));
        texto(tela, "TESTE DA DETECCAO (imagem espelhada)", Point(145, 38), 0.62, amarelo);
        texto(tela, rostoVisivel ? "Rosto detectado" : "Rosto NAO detectado", Point(145, 64), 0.56, rostoVisivel ? verde : vermelho);
        texto(tela, "Area percorrida com deteccao: " + to_string(int(cobertura)) + "% da largura   ESC: menu",
              Point(145, 90), 0.52, branco);
        if (rostoVisivel)   // onde a nave ficaria (sem calibrar: centro da imagem = centro da tela)
            nave.desenhar(tela, Point(int(clamp(cfg::largura * (0.5 + (detector.centro - 0.5) * 2.4), 36.0, cfg::largura - 36.0)), 470));
    }
};
