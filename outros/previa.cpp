// Gera imagens das telas (menu, partida com chefao/combo/impacto na Terra, pausa, nome e fim)
// para conferir o desenho sem webcam. Usa um ranking de teste (nao mexe no ranking.txt de verdade).
#define SDL_MAIN_HANDLED
#include "../classes/Jogo.h"
#include <cstdio>
#include <iostream>

struct Previa {
    static void salvar(Jogo& jogo, const Detector& d, Mat& tela, const string& nome, bool rosto = true) {
        jogo.desenhar(tela, d, rosto);
        cv::imwrite("outros/previa_" + nome + ".png", tela);
    }
    static void rodar() {
        Detector detector("assets/haarcascade_frontalface_default.xml");
        Som som;
        Jogo jogo("", som);
        std::remove("outros/ranking_previa.txt");
        jogo.ranking = Ranking("outros/ranking_previa.txt");
        jogo.ranking.adicionar("LUKE", 64);
        jogo.ranking.adicionar("LEIA", 41);
        Mat tela(cfg::altura, cfg::largura, CV_8UC3);
        salvar(jogo, detector, tela, "menu");
        jogo.mudar(Jogo::Fase::ComoJogar);
        salvar(jogo, detector, tela, "comojogar");
        jogo.mudar(Jogo::Fase::Menu);
        // partida
        jogo.teclar(SDLK_RETURN, true);
        for (int i = 0; i < 25; ++i) jogo.atualizar(0.03, true, 0.5);
        Partida& p = *jogo.partida;
        p.pontos = 47; p.vidas = 3; p.combo = 7;
        p.asteroides.clear();
        Asteroide r = p.criar(TipoAsteroide::Reto, 180); r.y = 300; p.asteroides.push_back(r);
        Explosao imp{760, cfg::superficieTerra(760), 0.18, 1.0, true};
        p.explosoes.push_back(imp);
        jogo.mensagem = "COMBO x2!"; jogo.tempoMensagem = 1.0;
        salvar(jogo, detector, tela, "partida");
        // mais tarde no impacto
        p.explosoes[0].tempo = 0.5; jogo.tempoMensagem = 0;
        salvar(jogo, detector, tela, "impacto");
        // pausa
        jogo.teclar(SDLK_p, true);
        salvar(jogo, detector, tela, "pausa");
        jogo.teclar(SDLK_p, true);
        // nome
        p.perdeu = true; p.acabaramVidas = true; jogo.novoRecorde = false;
        jogo.mudar(Jogo::Fase::Nome);
        jogo.digitar("joao");
        salvar(jogo, detector, tela, "nome");
        // fim (salva no ranking de teste)
        jogo.teclar(SDLK_RETURN, true);
        salvar(jogo, detector, tela, "fim");
        // alerta da nave-mae
        jogo.mudar(Jogo::Fase::Jogando);
        p.perdeu = false; p.acabaramVidas = false; p.explosoes.clear(); p.asteroides.clear();
        p.alertaOvni = 1.6;
        salvar(jogo, detector, tela, "alerta");
        p.alertaOvni = 0;
        // nave-mae disparando asteroide (vida cheia) e danificada (com fogo)
        p.ovni = Ovni(); p.ovni->desceu = true; p.ovni->x = 430; p.ovni->y = cfg::ovniY; p.ovni->tempo = 2; p.ovni->recarga = 0.2;
        Asteroide d1 = p.criar(TipoAsteroide::Reto, 430); p.ovni->disparar(10, 480, cfg::naveY, d1); d1.y = 290; d1.x = 450; p.asteroides.push_back(d1); p.ovni->recarga = 0.2;
        jogo.mensagem = "DESTRUA A NAVE-MAE!"; jogo.tempoMensagem = 1.5;
        salvar(jogo, detector, tela, "ovni");
        p.ovnisDestruidos = 1; p.ovni->vidaMax = 45; p.ovni->vida = 10; p.ovni->piscar = 0.05; jogo.tempoMensagem = 0;
        salvar(jogo, detector, tela, "ovni_danificado");
        p.ovni.reset(); p.asteroides.clear();
        // Terra explodindo
        jogo.tempoMensagem = 0;
        p.asteroides.clear(); p.perdeu = true; p.acabaramVidas = true;
        jogo.mudar(Jogo::Fase::Explodindo);
        for (double t : {0.7, 1.15, 1.6, 2.4, 3.6}) {
            jogo.tempoFase = t;
            salvar(jogo, detector, tela, "terra_" + to_string(int(t * 100)));
        }
        std::cout << "previas salvas em outros/ (posicao no ranking: " << jogo.posicaoRanking << ")\n";
    }
};

int main() { Previa::rodar(); return 0; }
