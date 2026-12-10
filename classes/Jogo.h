// ============================================================================
// Arquivo: Jogo.h
// O que e: o "controlador" do jogo: fases (menu, teste da camera, calibrar,
//          jogando, pausado, explodindo, nome, fim), teclas, sons e o desenho
//          de todas as telas (inclusive a Terra, a nave-mae alienigena e o top 3).
// Como funciona: o main.cpp chama, a cada quadro, atualizar() (regras) e
//                desenhar() (imagem). As regras da partida ficam na classe Partida.
// BASE facedetect: o desenho usa as mesmas funcoes do facedetect_extra.cpp:
//                  imagem PNG transparente (Sprite), retangulo transparente
//                  (cv::addWeighted) e texto (cv::putText).
// ============================================================================
#pragma once
#include <algorithm>
#include <cctype>
#include <optional>
#include <string>
#include <SDL2/SDL.h>
#include <opencv2/imgcodecs.hpp>
#include "Desenho.h"
#include "Detector.h"
#include "Partida.h"
#include "Ranking.h"
#include "Som.h"
#include "Sprite.h"

using namespace std;

class Jogo {
    friend struct Previa;   // usado so pelo outros/previa.cpp (gera imagens das telas para conferir)
public:
    // Fases (telas). Nome = digitar o nome quando a pontuacao entra no top 3.
    enum class Fase { Menu, ComoJogar, TesteCamera, Calibrar, Jogando, Pausado, Explodindo, Nome, Fim };
private:
    const string pasta;              // pasta do jogo (onde ficam assets/ e ranking.txt)
    Mat fundo;                       // imagem do ceu
    Sprite nave, rocha, rochaZigue, rochaResistente;   // imagens PNG transparentes do jogo
    Sprite naveMae;                  // a nave-mae alienigena (chefao)
    Sprite terra;                    // Terra no fundo (PNG transparente com a atmosfera)
    Sprite iconeReto, iconeZigue, iconeResistente;   // versoes pequenas para a tela "Como jogar"
    Sprite iconeNave;                                  // icone das vidas no placar
    Sprite iconeOvni;                                  // nave-mae pequena para a tela "Como jogar"
    Ranking ranking;                 // ranking.txt (top 3 com nome)
    Som& som;                        // sons (criado no main.cpp)
    optional<Partida> partida;       // a partida atual (vazia antes do primeiro jogo)
    Fase fase = Fase::Menu;          // tela atual
    int opcao = 0;                   // opcao marcada no menu (0 Jogar, 1 Como jogar, 2 Testar, 3 Sair)
    double neutro = 0.5, somaCentros = 0;   // calibracao: posicao "neutra" da cabeca
    int amostras = 0;                // calibracao: leituras ja feitas
    bool novoRecorde = false;        // bateu o recorde nesta partida?
    double tempoFase = 0;            // segundos desde que entrou na fase atual
    double menorX = 1, maiorX = 0;   // area percorrida no teste de deteccao
    string aviso;                    // mensagem de erro no menu (ex.: webcam indisponivel)
    double alertaVida = 0;           // segundos do aviso vermelho apos perder uma vida
    string mensagem;                 // "+1 VIDA", "TIRO TRIPLO!", "ESCUDO!" quando pega um item
    double tempoMensagem = 0;        // segundos que a mensagem ainda fica na tela
    int cameraAtual = 0;             // numero da webcam em uso (0 = padrao; tecla C troca)
    string nome;                     // nome sendo digitado (fase Nome)
    int posicaoRanking = -1;         // posicao que o jogador ficou no top 3 (-1 = nao entrou)
    double tremor = 0;               // segundos de tela tremendo (asteroide bateu na Terra)

    // corResistente(): matriz de cor (BGR -> BGR) que deixa o asteroide resistente alaranjado.
    static Mat corResistente() {
        static const float m[9] = {0.25f, 0.10f, 0.00f,
                                   0.00f, 0.55f, 0.25f,
                                   0.00f, 0.10f, 1.05f};
        return Mat(3, 3, CV_32F, const_cast<float*>(m)).clone();
    }
    // mudar(): troca de fase (de tela) e zera o tempo da fase.
    void mudar(Fase f) { fase = f; tempoFase = 0; }

public:
    // Construtor: carrega todas as imagens (PNG transparentes), o ranking e o fundo.
    Jogo(const string& p, Som& s)
        : pasta(p),
          nave(p + "assets/nave.png", 66),
          rocha(p + "assets/asteroide1.png", 70),
          rochaZigue(p + "assets/asteroide2.png", 86),
          rochaResistente(p + "assets/asteroide1.png", 112, corResistente()),
          naveMae(p + "assets/ovni.png", 240),
          terra(p + "assets/terra.png", cfg::largura, Mat(), false),
          iconeReto(p + "assets/asteroide1.png", 38),
          iconeZigue(p + "assets/asteroide2.png", 46),
          iconeResistente(p + "assets/asteroide1.png", 46, corResistente()),
          iconeNave(p + "assets/nave.png", 22),
          iconeOvni(p + "assets/ovni.png", 96),
          ranking(p + "ranking.txt"),
          som(s) {
        Mat original = cv::imread(p + "assets/ceu.png");
        if (original.empty()) throw runtime_error("Fundo ausente: assets/ceu.png");
        cv::resize(original, fundo, cv::Size(cfg::largura, cfg::altura));
    }

    // faseAtual(): tela atual (usada no modo --verificar do main.cpp).
    Fase faseAtual() const { return fase; }
    // precisaCamera(): na explosao, no nome e no fim de partida a webcam nao e lida.
    bool precisaCamera() const { return fase != Fase::Fim && fase != Fase::Explodindo && fase != Fase::Nome; }
    // definirAviso(): mostra uma mensagem de erro no menu.
    void definirAviso(const string& a) { aviso = a; }
    // definirCamera(): o main.cpp avisa qual webcam esta em uso (tecla C). Zera a barra do teste.
    void definirCamera(int c) { cameraAtual = c; aviso.clear(); menorX = 1; maiorX = 0; }
    // podeTrocarCamera(): a tecla C so troca a camera no menu e no teste de deteccao.
    bool podeTrocarCamera() const { return fase == Fase::Menu || fase == Fase::TesteCamera; }

    // novaPartida(): cria uma Partida com as mascaras de colisao das imagens.
    Partida novaPartida() const {
        return Partida(nave.mascara, rocha.mascara, rochaZigue.mascara, rochaResistente.mascara, naveMae.mascara);
    }

    // teclar(): teclas (setas, Enter, Esc, P, Backspace). Retorna false para sair do jogo.
    // 'cameraOk' diz se a webcam esta aberta.
    bool teclar(SDL_Keycode tecla, bool cameraOk) {
        const bool confirmar = tecla == SDLK_RETURN || tecla == SDLK_KP_ENTER || tecla == SDLK_SPACE;
        if (fase == Fase::Nome) {   // digitando o nome (as letras chegam por digitar())
            if (tecla == SDLK_BACKSPACE && !nome.empty()) nome.pop_back();
            if (tecla == SDLK_RETURN || tecla == SDLK_KP_ENTER || tecla == SDLK_ESCAPE) {
                posicaoRanking = ranking.adicionar(nome, partida->pontos);   // grava no ranking.txt
                mudar(Fase::Fim);
            }
        } else if (fase == Fase::Jogando && tecla == SDLK_p) {
            mudar(Fase::Pausado);
        } else if (fase == Fase::Pausado) {
            if (tecla == SDLK_p || confirmar) mudar(Fase::Jogando);
            if (tecla == SDLK_ESCAPE) mudar(Fase::Menu);
        } else if (fase == Fase::ComoJogar) {   // qualquer Enter/Esc volta ao menu
            if (confirmar || tecla == SDLK_ESCAPE) mudar(Fase::Menu);
        } else if (fase == Fase::Menu) {
            if (tecla == SDLK_UP || tecla == SDLK_w) opcao = (opcao + 3) % 4;
            if (tecla == SDLK_DOWN || tecla == SDLK_s) opcao = (opcao + 1) % 4;
            if (tecla == SDLK_ESCAPE) return false;
            if (confirmar) {
                if (opcao == 3) return false;
                if (opcao == 1) { mudar(Fase::ComoJogar); return true; }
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

    // digitar(): letras digitadas na fase Nome (o SDL manda o texto; ex.: "a").
    // Aceita so letras, numeros e espaco (o ';' estragaria o arquivo), em maiusculas, ate 12.
    void digitar(const char* texto) {
        if (fase != Fase::Nome) return;
        for (const char* c = texto; *c; ++c) {
            const unsigned char ch = static_cast<unsigned char>(*c);
            if (int(nome.size()) >= cfg::tamanhoNome) break;
            if (isalnum(ch) || (ch == ' ' && !nome.empty())) nome += char(toupper(ch));
        }
    }

    // atualizar(): chamada a cada quadro pelo laco do main.cpp (parte das REGRAS).
    // rostoVisivel = o Detector achou um rosto; centro = posicao do rosto (0 = esquerda, 1 = direita).
    void atualizar(double dt, bool rostoVisivel, double centro) {
        tempoFase += dt;
        alertaVida = max(0.0, alertaVida - dt);
        tempoMensagem = max(0.0, tempoMensagem - dt);
        tremor = max(0.0, tremor - dt);
        switch (fase) {
            case Fase::TesteCamera:
                if (rostoVisivel) { menorX = min(menorX, centro); maiorX = max(maiorX, centro); }
                break;
            case Fase::Calibrar:   // 20 leituras seguidas com o rosto definem o centro da cabeca
                // O jogador fica parado olhando a camera; a media dos centros vira a posicao "neutra".
                if (rostoVisivel) { somaCentros += centro; ++amostras; }
                else { amostras = 0; somaCentros = 0; }
                if (amostras >= 20) {
                    neutro = somaCentros / amostras;
                    partida = novaPartida();
                    novoRecorde = false;
                    alertaVida = 0;
                    tempoMensagem = 0;
                    tremor = 0;
                    posicaoRanking = -1;
                    mudar(Fase::Jogando);
                }
                break;
            case Fase::Jogando: {
                if (!rostoVisivel) break;   // sem rosto: partida pausada
                // Rosto -> posicao da nave: (centro - neutro) e quanto a cabeca saiu do meio.
                // Multiplicar por 2.4 faz um movimento pequeno da cabeca cobrir a tela inteira.
                const double alvo = cfg::largura * (0.5 + (centro - neutro) * 2.4);
                const int antes = partida->pontos;
                // A Partida move a nave ate o alvo, dispara, move asteroides, testa colisoes e conta pontos/vidas.
                const Eventos ev = partida->avancar(dt, alvo);
                // Sons de acordo com o que aconteceu neste quadro.
                if (ev.destruidos || ev.ovniDestruido) som.tocar("explosao");
                else if (ev.acertosResistente || ev.acertosOvni) som.tocar("acerto");
                else if (ev.ovniAtirou) som.tocar("disparo");
                // Novo recorde: passou o 1o colocado do ranking (o arquivo so e gravado no fim, com o nome).
                if (partida->pontos > antes && partida->pontos > ranking.recorde() && !novoRecorde) {
                    novoRecorde = true;
                    som.tocar("recorde", false);
                }
                if (ev.atingiramTerra) {   // asteroide bateu na Terra: tela treme e aviso vermelho
                    tremor = 0.35;
                    if (!partida->perdeu) { som.tocar("vida"); alertaVida = 0.6; }
                }
                if (ev.subiuCombo) { mensagem = "COMBO x" + to_string(ev.subiuCombo) + "!"; tempoMensagem = 1.2; som.tocar("combo", false); }
                if (ev.alertaOvni) som.tocar("alerta");   // sirene: o alerta aparece na tela (desenharAlerta)
                if (ev.ovniApareceu) { mensagem = "DESTRUA A NAVE-MAE!"; tempoMensagem = 2.0; }
                if (ev.ovniDestruido) { mensagem = "AMEACA NEUTRALIZADA!"; tempoMensagem = 2.2; tremor = 0.35; }
                if (ev.pegouPowerUp >= 0) {   // pegou um item: som e mensagem no meio da tela
                    const char* nomes[3] = {"+1 VIDA", "TIRO TRIPLO!", "ESCUDO!"};
                    mensagem = nomes[ev.pegouPowerUp];
                    tempoMensagem = 1.2;
                    som.tocar("powerup");
                }
                if (ev.escudoSalvou) { som.tocar("explosao"); mensagem = "O ESCUDO TE SALVOU!"; tempoMensagem = 1.2; }
                if (partida->perdeu) {   // batida na nave ou acabaram as vidas (a Terra explode)
                    som.tocar(partida->acabaramVidas ? "terra" : "fim");
                    mudar(Fase::Explodindo);
                }
                break;
            }
            case Fase::Pausado: {
                break;   // nada se mexe ate apertar P de novo
                break;
            }
            case Fase::Explodindo:
                partida->avancarExplosoes(dt);
                // A animacao da Terra explodindo e mais longa que a da nave.
                if (tempoFase > (partida->acabaramVidas ? cfg::tempoFimDaTerra : cfg::tempoExplosaoNave)) {
                    // Entrou no top 3? Pede o nome. Senao, vai direto para o fim.
                    if (ranking.entraNoTop(partida->pontos)) { nome.clear(); mudar(Fase::Nome); }
                    else mudar(Fase::Fim);
                }
                break;
            default: break;
        }
    }

    // ============================ DESENHO ============================
    // Tudo e desenhado numa imagem do OpenCV (cv::Mat); depois o main.cpp mostra essa imagem.

    // desenharExplosao(): circulos que crescem e somem (cv::circle + cv::addWeighted para o fade).
    void desenharExplosao(Mat& tela, const Explosao& e) const {
        if (e.tempo < 0) return;   // explosao "atrasada" (nave-mae explodindo em sequencia)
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

    // desenharImpacto(): asteroide batendo na Terra. Tudo com OpenCV, desenhado numa copia
    // da area (camada) e misturado com cv::addWeighted para ir sumindo.
    //   1) clarao branco  2) bola de fogo subindo  3) onda de choque achatada no chao
    //   4) pedacos voando para cima e caindo (parabola)  5) fumaca subindo
    void desenharImpacto(Mat& tela, const Explosao& e) const {
        const double t = e.tempo / e.duracao();   // 0 no comeco, 1 no fim
        const double k = e.escala;
        const Rect area = Rect(int(e.x) - int(190 * k) - 10, int(e.y) - int(150 * k) - 10, int(380 * k) + 20, int(190 * k) + 20)
                          & Rect(0, 0, tela.cols, tela.rows);
        if (area.empty()) return;
        Mat roi = tela(area), camada = roi.clone();
        const Point c(int(e.x) - area.x, int(e.y) - area.y);
        // 3) Onda de choque: elipse que cresce rente ao chao
        cv::ellipse(camada, c, cv::Size(int((20 + 170 * t) * k), int((5 + 22 * t) * k)), 0, 0, 360,
                    Scalar(255, 235, 200), max(1, int(4 * (1 - t))), cv::LINE_AA);
        // 2) Bola de fogo: meia elipse que sobe e cresce (laranja por fora, amarela por dentro)
        const int sobe = int(40 * t * k);
        cv::ellipse(camada, c - Point(0, sobe), cv::Size(int((25 + 55 * t) * k), int((20 + 45 * t) * k)), 0, 180, 360,
                    Scalar(30, 110, 255), cv::FILLED, cv::LINE_AA);
        cv::ellipse(camada, c - Point(0, sobe), cv::Size(int((14 + 30 * t) * k), int((12 + 25 * t) * k)), 0, 180, 360,
                    Scalar(120, 230, 255), cv::FILLED, cv::LINE_AA);
        // 1) Clarao: so no comeco, pequeno (amarelo claro por fora, branco no meio)
        if (t < 0.22) {
            cv::circle(camada, c, int((14 + 40 * t) * k), Scalar(170, 240, 255), cv::FILLED, cv::LINE_AA);
            cv::circle(camada, c, int((7 + 18 * t) * k), Scalar(255, 255, 255), cv::FILLED, cv::LINE_AA);
        }
        // 5) Fumaca: circulos cinzas que sobem depois do fogo
        if (t > 0.3)
            for (int i = 0; i < 3; ++i)
                cv::circle(camada, c + Point(int((i - 1) * 22 * k), -int((30 + 90 * (t - 0.3)) * k)),
                           int((14 + 18 * t) * k), Scalar(90, 85, 85), cv::FILLED, cv::LINE_AA);
        // 4) Pedacos: cada um sai com uma velocidade e a gravidade puxa de volta (y = vy*t - g*t^2/2)
        for (int i = 0; i < 12; ++i) {
            const double vx = (i - 5.5) * 28 * k, vy = (220 + 40 * (i % 3)) * k, s = e.tempo;
            const Point p = c + Point(int(vx * s), -int(vy * s - 420 * s * s));
            if (p.y <= c.y) cv::circle(camada, p, max(1, int(3 * k * (1 - t)) + 1), Scalar(40, 160, 255), cv::FILLED, cv::LINE_AA);
        }
        cv::addWeighted(camada, 1 - t * t, roi, t * t, 0, roi);
    }

    // desenharFogo(): fogo saindo de um ponto (nave-mae danificada).
    //   1) brilho laranja  2) linguas de fogo para cima que tremem com sin(tempo)  3) brasas subindo.
    //   Tudo e desenhado numa camada preta separada, desfocado com cv::GaussianBlur (fica com
    //   cara de luz) e SOMADO na tela com cv::add.
    static void desenharFogo(Mat& tela, Point c, int r, double t) {
        const Rect area = Rect(c.x - 2 * r, c.y - 3 * r, 4 * r, 4 * r) & Rect(0, 0, tela.cols, tela.rows);
        if (area.empty()) return;
        Mat roi = tela(area);
        Mat fogo = Mat::zeros(roi.size(), roi.type());   // camada so com o fogo (fundo preto)
        const Point o = c - area.tl();                    // centro dentro da area
        // 1) Brilho
        cv::circle(fogo, o, int(r * 0.9), Scalar(0, 60, 170), cv::FILLED, cv::LINE_AA);
        // 2) Linguas de fogo: 12 chamas finas saindo para cima, cada uma com altura que treme
        for (int i = 0; i < 12; ++i) {
            const double ang = cfg::PI * (1.1 + 0.8 * i / 11.0);                   // metade de cima
            const double treme = 0.7 + 0.3 * sin(t * 15 + i * 2.1) + 0.2 * sin(t * 31 + i * 0.7);
            const double comp = r * (0.6 + 0.6 * (0.5 + 0.5 * sin(i * 4.7))) * treme;
            const Point base(o.x + int(cos(ang) * r * 0.5), o.y + int(sin(ang) * r * 0.5));
            const Point ponta(base.x + int(cos(ang) * comp * 0.3 + 4 * sin(t * 9 + i)), base.y - int(comp * 1.5));
            const Point lado(int(-sin(ang) * r * 0.22), int(cos(ang) * r * 0.22));
            const Point externa[3] = {base + lado, ponta, base - lado};
            cv::fillConvexPoly(fogo, externa, 3, Scalar(10, 80, 255), cv::LINE_AA);          // laranja
            const Point meio((base.x + ponta.x) / 2, (base.y + ponta.y) / 2);
            const Point interna[3] = {base + lado / 2, meio, base - lado / 2};
            cv::fillConvexPoly(fogo, interna, 3, Scalar(90, 230, 255), cv::LINE_AA);         // amarelo
        }
        // 3) Brasas: sobem e somem (a posicao repete com fmod)
        for (int i = 0; i < 8; ++i) {
            const double vida = fmod(t * 0.8 + i * 0.29, 1.0);   // 0 a 1
            const Point p(o.x + int(sin(i * 12.9) * r * 0.6), o.y - int(vida * r * 2.2));
            cv::circle(fogo, p, max(1, int(4 * (1 - vida))), Scalar(60, 180, 255), cv::FILLED, cv::LINE_AA);
        }
        cv::GaussianBlur(fogo, fogo, cv::Size(0, 0), 3.5);   // desfoca: fica com cara de luz
        cv::add(roi, fogo, roi);                              // soma a luz do fogo na tela
    }

    // desenharOvni(): a nave-mae: imagem PNG, luzes piscando na borda, raio verde juntando embaixo
    // antes de cada disparo de asteroide e fogo quando esta com menos da metade da vida.
    void desenharOvni(Mat& tela, const Ovni& o) const {
        const Point c(int(o.x), int(o.y));
        naveMae.desenhar(tela, c, o.piscar > 0 ? 0.6 : 0);
        // 1) Luzes da borda: 9 bolinhas na frente do disco (meia elipse); a cor "anda" com o tempo
        const Scalar cores[3] = {Scalar(80, 80, 255), Scalar(80, 255, 255), Scalar(255, 200, 80)};
        for (int i = 0; i < 9; ++i) {
            const double ang = cfg::PI * (0.15 + 0.7 * i / 8.0);   // parte de baixo do disco (da frente)
            const Point p(c.x + int(cos(ang) * 108), c.y + 8 + int(sin(ang) * 14));
            const Scalar cor = cores[(i + int(o.tempo * 6)) % 3];
            cv::circle(tela, p, 4, cor, cv::FILLED, cv::LINE_AA);
        }
        // 2) Raio verde juntando embaixo nos ultimos 0,6 s antes do disparo (aviso para o jogador)
        if (o.chegou() && o.recarga < 0.6) {
            const double carga = 1 - o.recarga / 0.6;   // 0 -> 1
            cv::circle(tela, c + Point(0, 40), int(4 + 10 * carga), Scalar(140, 255, 140), cv::FILLED, cv::LINE_AA);
            cv::circle(tela, c + Point(0, 40), int(2 + 5 * carga), Scalar(255, 255, 255), cv::FILLED, cv::LINE_AA);
        }
        // 3) Danificada: fogo saindo do casco (dois pontos; o segundo so com menos de 1/4 da vida)
        if (o.vida * 2 < o.vidaMax) desenharFogo(tela, c + Point(55, 0), 16, o.tempo);
        if (o.vida * 4 < o.vidaMax) desenharFogo(tela, c + Point(-70, 5), 14, o.tempo + 1.7);
    }

    // desenharAlerta(): faixa vermelha piscando antes da nave-mae aparecer (com a sirene tocando).
    void desenharAlerta(Mat& tela) const {
        if (!partida || partida->alertaOvni <= 0) return;
        const bool aceso = int(partida->alertaOvni * 4) % 2 == 0;
        const Rect faixa(0, 205, cfg::largura, 100);
        Mat area = tela(faixa);
        cv::addWeighted(area, 0.45, Mat(area.size(), area.type(), Scalar(20, 20, aceso ? 170 : 90)), 0.55, 0, area);
        cv::line(tela, Point(0, 205), Point(cfg::largura, 205), vermelho, 2);
        cv::line(tela, Point(0, 305), Point(cfg::largura, 305), vermelho, 2);
        texto(tela, "! ALERTA !", Point(cfg::largura / 2, 245), 1.1, aceso ? amarelo : branco, true);
        texto(tela, "NAVE ALIENIGENA GIGANTE DETECTADA EM ROTA PARA A TERRA", Point(cfg::largura / 2, 285), 0.66, branco, true);
    }

    // desenharFimDaTerra(): acabaram as vidas -> a Terra explode (animacao de 5 s, t em segundos).
    //   0 a 1,2 s: fendas de lava se abrindo e a Terra ficando vermelha
    //   1,0 a 1,8 s: clarao branco (desenharClaraoFinal)
    //   depois: pedacos voando para cima girando, onda de choque e brilho no lugar da Terra
    // Os "sorteios" usam sin(i * numero) para dar sempre o mesmo desenho (sem aleatorio).
    void desenharFimDaTerra(Mat& tela, double t) const {
        if (t < 1.2) {
            terra.desenhar(tela, Point(cfg::largura / 2, int(cfg::terraTopo) + 40));
            // Terra avermelhando: mistura a faixa da Terra com vermelho
            const Rect faixa(0, int(cfg::terraTopo) - 10, cfg::largura, cfg::altura - int(cfg::terraTopo) + 10);
            Mat area = tela(faixa);
            const double v = min(1.0, t / 1.2) * 0.55;
            cv::addWeighted(area, 1 - v, Mat(area.size(), area.type(), Scalar(20, 40, 200)), v, 0, area);
            // Fendas: linhas tortas que crescem a partir de pontos da superficie
            for (int i = 0; i < 9; ++i) {
                double x = 60 + i * 105 + 30 * sin(i * 7.1), y = cfg::superficieTerra(x) + 6;
                const int passos = int(min(1.0, t / 1.0) * 7);
                for (int k = 0; k < passos; ++k) {
                    const double nx = x + 22 * sin(i * 3.7 + k * 1.9), ny = y + 14;
                    cv::line(tela, Point(int(x), int(y)), Point(int(nx), int(ny)), Scalar(0, 30, 160), 5, cv::LINE_AA);
                    cv::line(tela, Point(int(x), int(y)), Point(int(nx), int(ny)), Scalar(60, 200, 255), 2, cv::LINE_AA);
                    x = nx; y = ny;
                }
            }
            return;
        }
        const double s = t - 1.2;   // segundos depois da explosao
        // Brilho no lugar da Terra (vai apagando)
        const double brilho = max(0.0, 1 - s / 3.5);
        Mat baixo = tela(Rect(0, 380, cfg::largura, cfg::altura - 380));
        Mat camada = baixo.clone();
        cv::ellipse(camada, Point(cfg::largura / 2, cfg::altura - 380 + 120), cv::Size(700, 200), 0, 0, 360,
                    Scalar(30, 110, 255), cv::FILLED, cv::LINE_AA);
        cv::addWeighted(camada, 0.6 * brilho, baixo, 1 - 0.6 * brilho, 0, baixo);
        // Onda de choque: elipse enorme crescendo
        const int rx = int(80 + 650 * s), ry = int(30 + 230 * s);
        if (s < 2.2) cv::ellipse(tela, Point(cfg::largura / 2, int(cfg::terraTopo) + 60), cv::Size(rx, ry), 0, 0, 360,
                                 Scalar(150, 220, 255), max(1, int(8 * (1 - s / 2.2))), cv::LINE_AA);
        // Pedacos da Terra: quadrilateros girando, voando para cima e caindo (parabola)
        const Scalar cores[4] = {Scalar(150, 80, 25), Scalar(60, 130, 70), Scalar(80, 120, 150), Scalar(40, 120, 255)};
        for (int i = 0; i < 46; ++i) {
            const double x0 = 20 + i * 20.5, y0 = cfg::superficieTerra(x0) + 20;
            const double vx = 160 * sin(i * 4.3), vy = 260 + 200 * (0.5 + 0.5 * sin(i * 2.9));
            const Point centro(int(x0 + vx * s), int(y0 - vy * s + 70 * s * s));
            const double tam = 5 + 9 * (0.5 + 0.5 * sin(i * 5.7)), giro = s * (2 + i % 5) + i;
            Point canto[4];
            for (int k = 0; k < 4; ++k) {
                const double ang = giro + k * cfg::PI / 2 + 0.3 * sin(i + k);
                canto[k] = centro + Point(int(cos(ang) * tam), int(sin(ang) * tam * 0.8));
            }
            cv::fillConvexPoly(tela, canto, 4, cores[i % 4], cv::LINE_AA);
        }
    }

    // desenharClaraoFinal(): clarao branco que cobre a tela e o texto "A TERRA FOI DESTRUIDA".
    void desenharClaraoFinal(Mat& tela, double t) const {
        const double clarao = t < 1.0 ? 0 : t < 1.3 ? (t - 1.0) / 0.3 : max(0.0, 1 - (t - 1.3) / 0.9);
        if (clarao > 0) cv::addWeighted(tela, 1 - 0.9 * clarao, Mat(tela.size(), tela.type(), Scalar(220, 245, 255)), 0.9 * clarao, 0, tela);
        if (t > 2.3) {
            const double a = min(1.0, (t - 2.3) / 0.8);   // aparece aos poucos
            Mat area = tela(Rect(0, 215, cfg::largura, 90));
            cv::addWeighted(area, 1 - 0.6 * a, Mat(area.size(), area.type(), Scalar(10, 5, 5)), 0.6 * a, 0, area);
            texto(tela, "A TERRA FOI DESTRUIDA", Point(cfg::largura / 2, 268), 1.4, vermelho * a, true);
        }
    }

    // desenharVidaOvni(): barra de vida da nave-mae fixa no alto da tela (vermelha, encolhe a cada tiro).
    void desenharVidaOvni(Mat& tela) const {
        if (!partida->ovni) return;
        const Rect barra(400, 80, 200, 12);
        cv::rectangle(tela, barra, Scalar(40, 30, 30), cv::FILLED);
        cv::rectangle(tela, Rect(barra.x, barra.y, barra.width * partida->ovni->vida / partida->ovni->vidaMax, barra.height),
                      Scalar(60, 60, 235), cv::FILLED);
        cv::rectangle(tela, barra, branco, 1);
        // numero da nave-mae (#1, #2...) e a vida que falta
        texto(tela, "NAVE-MAE #" + to_string(partida->ovnisDestruidos + 1), Point(270, 91), 0.5, vermelho);
        texto(tela, to_string(partida->ovni->vida), Point(612, 91), 0.45, branco);
    }

    // desenharPowerUp(): desenha um item com OpenCV: circulo brilhante e o simbolo do poder dentro.
    static void desenharPowerUp(Mat& tela, TipoPowerUp tipo, Point c, int r, double pulso = 0) {
        const Scalar cor = tipo == TipoPowerUp::Vida ? Scalar(90, 80, 240)            // vermelho
                         : tipo == TipoPowerUp::TiroTriplo ? Scalar(60, 200, 255)     // amarelo
                         : Scalar(255, 190, 70);                                      // azul
        const int brilho = r + 4 + int(3 * sin(pulso * 8));
        cv::circle(tela, c, brilho, cor * 0.5, 2, cv::LINE_AA);
        cv::circle(tela, c, r, Scalar(40, 25, 25), cv::FILLED, cv::LINE_AA);
        cv::circle(tela, c, r, cor, 2, cv::LINE_AA);
        const double k = r / 17.0;
        auto P = [&](double x, double y) { return c + Point(int(x * k), int(y * k)); };
        if (tipo == TipoPowerUp::Vida) {   // coracao: dois circulos + triangulo
            cv::circle(tela, P(-4.5, -3), int(5 * k), cor, cv::FILLED, cv::LINE_AA);
            cv::circle(tela, P(4.5, -3), int(5 * k), cor, cv::FILLED, cv::LINE_AA);
            const Point tri[3] = {P(-9.5, -1), P(9.5, -1), P(0, 10)};
            cv::fillConvexPoly(tela, tri, 3, cor, cv::LINE_AA);
        } else if (tipo == TipoPowerUp::TiroTriplo) {   // tres lasers em leque
            cv::line(tela, P(0, 9), P(0, -10), cor, 2, cv::LINE_AA);
            cv::line(tela, P(-3, 9), P(-9, -8), cor, 2, cv::LINE_AA);
            cv::line(tela, P(3, 9), P(9, -8), cor, 2, cv::LINE_AA);
        } else {   // escudo
            const Point esc[5] = {P(-9, -9), P(9, -9), P(9, 1), P(0, 10), P(-9, 1)};
            cv::fillConvexPoly(tela, esc, 5, cor, cv::LINE_AA);
            cv::line(tela, P(0, -6), P(0, 6), Scalar(40, 25, 25), 2, cv::LINE_AA);
        }
    }

    // desenharEscudo(): circulo azul em volta da nave enquanto o escudo esta ligado
    // (pisca nos ultimos 2 segundos).
    void desenharEscudo(Mat& tela) const {
        if (!partida || partida->escudo <= 0) return;
        if (partida->escudo < 2 && int(partida->escudo * 8) % 2) return;
        const Point c(int(partida->naveX), cfg::naveY);
        const Rect area = Rect(c.x - 48, c.y - 48, 96, 96) & Rect(0, 0, tela.cols, tela.rows);
        Mat roi = tela(area), camada = roi.clone();
        cv::circle(camada, c - area.tl(), 42, Scalar(255, 170, 60), cv::FILLED, cv::LINE_AA);
        cv::addWeighted(camada, 0.25, roi, 0.75, 0, roi);
        cv::circle(tela, c, 42, Scalar(255, 210, 120), 2, cv::LINE_AA);
    }

    // desenharPartida(): asteroides (PNG), nave-mae, lasers, itens e explosoes.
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
        if (fase == Fase::Jogando || fase == Fase::Pausado)
            for (const Laser& t : partida->tiros) {
                cv::line(tela, Point(int(t.x), int(t.y) - 11), Point(int(t.x), int(t.y) + 11), Scalar(210, 195, 55), 5, cv::LINE_AA);
                cv::line(tela, Point(int(t.x), int(t.y) - 10), Point(int(t.x), int(t.y) + 10), Scalar(255, 255, 255), 2, cv::LINE_AA);
            }
        if (partida->ovni) desenharOvni(tela, *partida->ovni);
        for (const PowerUp& p : partida->powerUps)
            desenharPowerUp(tela, p.tipo, Point(int(p.x), int(p.y)), cfg::raioPowerUp, p.tempo);
        for (const Explosao& e : partida->explosoes) {
            if (e.naTerra) desenharImpacto(tela, e);
            else desenharExplosao(tela, e);
        }
    }

    // desenhar(): monta a tela inteira do quadro: fundo, Terra, partida, nave, placar,
    // previa da webcam (canto superior direito) e o painel da fase atual.
    void desenhar(Mat& tela, const Detector& detector, bool rostoVisivel) const {
        if (fase == Fase::TesteCamera) { desenharTeste(tela, detector, rostoVisivel); return; }
        fundo.copyTo(tela);
        // A Terra fica atras de tudo. Se acabaram as vidas, no lugar dela vem a animacao da explosao
        // (e depois, no nome e no fim, ela nao aparece mais).
        const bool telaDeMenu = fase == Fase::Menu || fase == Fase::ComoJogar;
        const bool terraDestruida = partida && partida->acabaramVidas && !telaDeMenu && fase != Fase::Calibrar;
        if (!terraDestruida) terra.desenhar(tela, Point(cfg::largura / 2, int(cfg::terraTopo) + 40));
        else if (fase == Fase::Explodindo) desenharFimDaTerra(tela, tempoFase);
        const bool emPartida = fase == Fase::Jogando || fase == Fase::Pausado || fase == Fase::Explodindo
                            || fase == Fase::Nome || fase == Fase::Fim;
        if (emPartida) desenharPartida(tela);
        // Nave: some quando explode; se foi a Terra que explodiu, a nave continua la (sozinha).
        if ((fase != Fase::Explodindo && fase != Fase::Fim && fase != Fase::Menu && fase != Fase::Nome) || terraDestruida)
            if (!telaDeMenu) nave.desenhar(tela, Point(emPartida ? int(partida->naveX) : cfg::largura / 2, cfg::naveY));
        if (fase == Fase::Jogando || fase == Fase::Pausado) desenharAlerta(tela);
        if (terraDestruida && fase == Fase::Explodindo) desenharClaraoFinal(tela, tempoFase);
        if (fase == Fase::Jogando || fase == Fase::Pausado) desenharEscudo(tela);
        // Tela tremendo: desloca a imagem alguns pixels (cv::warpAffine com uma translacao).
        // Na Terra explodindo, treme forte no primeiro segundo e meio.
        const double tremeFim = terraDestruida && fase == Fase::Explodindo && tempoFase < 1.6 ? 1.6 - tempoFase : 0;
        if ((tremor > 0 && fase == Fase::Jogando) || tremeFim > 0) {
            const double forca = tremeFim > 0 ? 14 * tremeFim : 9 * tremor / 0.35;
            const double fase2 = tremeFim > 0 ? tempoFase : tremor;
            const double m[6] = {1, 0, forca * sin(fase2 * 90), 0, 1, forca * cos(fase2 * 70)};   // matriz de translacao
            const Mat desloca(2, 3, CV_64F, const_cast<double*>(m));
            cv::warpAffine(tela, tela, desloca, tela.size(), cv::INTER_LINEAR, cv::BORDER_REPLICATE);
        }

        if (fase != Fase::ComoJogar) {   // na tela "Como jogar" o painel ocupa quase tudo
            texto(tela, "STAR WARS", Point(28, 41), 0.78);
            texto(tela, "RECORDE  " + to_string(ranking.recorde()), Point(28, 70), 0.52, laranja);
        }
        if (emPartida) {
            texto(tela, "PONTOS  " + to_string(partida->pontos), Point(cfg::largura / 2, 44), 0.85, branco, true);
            texto(tela, "TEMPO  " + relogio(partida->tempo), Point(28, 96), 0.52, laranja);
            desenharVidas(tela);
            if (novoRecorde) texto(tela, "NOVO RECORDE", Point(cfg::largura / 2, 68), 0.48, amarelo, true);
            if (partida->combo >= 2)   // combo e multiplicador (coluna da esquerda, abaixo das vidas)
                texto(tela, "COMBO " + to_string(partida->combo) + "  x" + to_string(partida->multiplicador()),
                      Point(28, 152), 0.55, partida->multiplicador() > 1 ? amarelo : laranja);
            desenharVidaOvni(tela);
            desenharPoderes(tela);
        }
        if (!detector.previa.empty() && fase != Fase::Fim && fase != Fase::Nome) {
            const Rect quadro(cfg::largura - 171, 14, 156, 117);
            cv::resize(detector.previa, tela(quadro), quadro.size());
            cv::rectangle(tela, quadro, rostoVisivel ? verde : vermelho, 1);
        }
        switch (fase) {
            case Fase::Menu: desenharMenu(tela); break;
            case Fase::ComoJogar: desenharComoJogar(tela); break;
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
            case Fase::Pausado:
                painel(tela, Rect(280, 190, 400, 130));
                texto(tela, "PAUSADO", Point(cfg::largura / 2, 245), 1.2, branco, true);
                texto(tela, "P: continuar      ESC: menu", Point(cfg::largura / 2, 290), 0.6, azulClaro, true);
                break;
            case Fase::Nome: desenharNome(tela); break;
            case Fase::Fim: desenharFim(tela); break;
            default: break;
        }
    }

    // desenharVidas(): vidas no placar e aviso vermelho na borda de baixo quando um asteroide bate na Terra.
    void desenharVidas(Mat& tela) const {
        texto(tela, "VIDAS", Point(28, 124), 0.52, laranja);
        for (int i = 0; i < cfg::vidasIniciais; ++i) {
            const Point p(104 + i * 26, 117);
            if (i < partida->vidas) iconeNave.desenhar(tela, p);
            else cv::circle(tela, p, 7, cinza, 1, cv::LINE_AA);
        }
        if (alertaVida > 0) {
            const Rect faixa(0, cfg::altura - 46, cfg::largura, 46);
            Mat area = tela(faixa);
            cv::addWeighted(area, 1 - alertaVida, Mat(area.size(), area.type(), Scalar(40, 40, 230)), alertaVida, 0, area);
            texto(tela, "A TERRA FOI ATINGIDA!  -1 VIDA", Point(cfg::largura / 2, cfg::altura - 16), 0.8, branco, true);
        }
    }

    // desenharPoderes(): poderes ligados (com os segundos que faltam) e a mensagem de quando pega um item.
    void desenharPoderes(Mat& tela) const {
        int y = 182;
        if (partida->tiroTriplo > 0) {
            desenharPowerUp(tela, TipoPowerUp::TiroTriplo, Point(38, y - 5), 10);
            texto(tela, "TIRO TRIPLO  " + to_string(int(ceil(partida->tiroTriplo))) + "s", Point(56, y), 0.5, amarelo);
            y += 28;
        }
        if (partida->escudo > 0) {
            desenharPowerUp(tela, TipoPowerUp::Escudo, Point(38, y - 5), 10);
            texto(tela, "ESCUDO  " + to_string(int(ceil(partida->escudo))) + "s", Point(56, y), 0.5, azulClaro);
        }
        if (tempoMensagem > 0 && fase == Fase::Jogando)
            texto(tela, mensagem, Point(cfg::largura / 2, 280 - int((1.2 - tempoMensagem) * 20)), 1.0, amarelo, true);
    }

    // desenharMenu(): menu limpo: titulo, uma frase, 4 botoes e uma linha de controles embaixo.
    // As explicacoes (asteroides, itens, nave-mae) ficam na tela "Como jogar".
    void desenharMenu(Mat& tela) const {
        painel(tela, Rect(290, 92, 380, 385));
        texto(tela, "STAR WARS", Point(cfg::largura / 2, 152), 1.5, branco, true);
        texto(tela, "Defenda a Terra!", Point(cfg::largura / 2, 188), 0.65, azulClaro, true);
        const char* nomes[4] = {"Jogar", "Como jogar", "Testar deteccao", "Sair"};
        for (int i = 0; i < 4; ++i) {
            const Rect r(340, 214 + i * 54, 280, 42);
            const bool marcado = i == opcao;
            if (marcado) painel(tela, r, 0.5);   // botao marcado fica um pouco mais escuro
            cv::rectangle(tela, r, marcado ? amarelo : Scalar(110, 90, 80), marcado ? 2 : 1, cv::LINE_AA);
            texto(tela, nomes[i], Point(r.x + r.width / 2, r.y + 29), 0.72, marcado ? amarelo : branco, true);
        }
        texto(tela, "ENTER: escolher    C: camera " + to_string(cameraAtual) + "    F11: tela cheia",
              Point(cfg::largura / 2, 455), 0.48, azulClaro, true);
        if (!aviso.empty()) texto(tela, aviso, Point(cfg::largura / 2, 515), 0.55, vermelho, true);
    }

    // desenharComoJogar(): explicacoes do jogo em 3 colunas:
    // objetivo e controles (esquerda), asteroides e itens (meio), nave-mae e combo (direita).
    void desenharComoJogar(Mat& tela) const {
        painel(tela, Rect(60, 60, 840, 430));
        texto(tela, "COMO JOGAR", Point(cfg::largura / 2, 104), 1.1, branco, true);
        // Objetivo e controles
        texto(tela, "Objetivo", Point(95, 150), 0.62, laranja);
        texto(tela, "Defenda a Terra.", Point(95, 178), 0.5);
        texto(tela, "Asteroide que bate", Point(95, 200), 0.5);
        texto(tela, "nela tira 1 vida.", Point(95, 222), 0.5);
        texto(tela, "Controles", Point(95, 268), 0.62, laranja);
        texto(tela, "Cabeca: move a nave", Point(95, 296), 0.5);
        texto(tela, "A nave atira sozinha", Point(95, 318), 0.5);
        texto(tela, "P: pausar", Point(95, 340), 0.5);
        texto(tela, "F11: tela cheia", Point(95, 362), 0.5);
        texto(tela, "ESC: menu", Point(95, 384), 0.5);
        // Asteroides
        texto(tela, "Asteroides", Point(345, 150), 0.62, laranja);
        iconeReto.desenhar(tela, Point(365, 180), 0);
        texto(tela, "Reto: 1 ponto", Point(395, 186), 0.5);
        iconeZigue.desenhar(tela, Point(365, 225), 0);
        texto(tela, "Zigue-zague: 2 pontos", Point(395, 231), 0.5);
        iconeResistente.desenhar(tela, Point(365, 272), 0);
        texto(tela, "Resistente: 3 tiros, 3 pts", Point(395, 278), 0.5);
        // Itens
        texto(tela, "Itens", Point(345, 326), 0.62, laranja);
        desenharPowerUp(tela, TipoPowerUp::Vida, Point(365, 352), 12);
        texto(tela, "+1 vida", Point(395, 358), 0.5);
        desenharPowerUp(tela, TipoPowerUp::TiroTriplo, Point(365, 386), 12);
        texto(tela, "Tiro triplo por 8 s", Point(395, 392), 0.5);
        desenharPowerUp(tela, TipoPowerUp::Escudo, Point(365, 420), 12);
        texto(tela, "Escudo: aguenta 1 batida", Point(395, 426), 0.5);
        // Nave-mae e combo
        texto(tela, "Nave-mae", Point(660, 150), 0.62, laranja);
        iconeOvni.desenhar(tela, Point(735, 190), 0);
        texto(tela, "Aparece com 30 pontos", Point(660, 245), 0.5);
        texto(tela, "e depois a cada 50.", Point(660, 267), 0.5);
        texto(tela, "Dispara asteroides", Point(660, 289), 0.5);
        texto(tela, "mirados em voce.", Point(660, 311), 0.5);
        texto(tela, "Cada uma e mais forte.", Point(660, 333), 0.5);
        texto(tela, "Combo", Point(660, 380), 0.62, laranja);
        texto(tela, "Destrua seguidos:", Point(660, 408), 0.5);
        texto(tela, "pontos x2 e x3.", Point(660, 430), 0.5);
        texto(tela, "ENTER ou ESC: voltar", Point(cfg::largura / 2, 472), 0.55, azulClaro, true);
    }

    // desenharNome(): o jogador entrou no top 3 e digita o nome (cursor piscando).
    void desenharNome(Mat& tela) const {
        painel(tela, Rect(230, 150, 500, 240));
        texto(tela, novoRecorde ? "NOVO RECORDE!" : "VOCE ENTROU NO TOP 3!", Point(cfg::largura / 2, 195), 1.0, amarelo, true);
        texto(tela, "Pontos: " + to_string(partida->pontos), Point(cfg::largura / 2, 232), 0.7, branco, true);
        texto(tela, "Digite seu nome:", Point(cfg::largura / 2, 270), 0.6, azulClaro, true);
        const Rect caixa(330, 285, 300, 44);
        cv::rectangle(tela, caixa, amarelo, 2);
        const bool cursor = int(tempoFase * 2) % 2 == 0;
        texto(tela, nome + (cursor ? "_" : " "), Point(cfg::largura / 2, 316), 0.8, branco, true);
        texto(tela, "ENTER: salvar      BACKSPACE: apagar", Point(cfg::largura / 2, 365), 0.52, azulClaro, true);
    }

    // desenharFim(): tela de fim de partida (motivo, pontos, tempo e o TOP 3 do ranking.txt).
    void desenharFim(Mat& tela) const {
        painel(tela, Rect(230, 110, 500, 330));
        texto(tela, "Fim de partida", Point(cfg::largura / 2, 152), 1.2, branco, true);
        texto(tela, partida->acabaramVidas ? "A Terra foi destruida: ataques demais a atingiram."
                    : "Um asteroide atingiu a nave.",
              Point(cfg::largura / 2, 182), 0.52, vermelho, true);
        texto(tela, "Pontos: " + to_string(partida->pontos) + "     Tempo: " + relogio(partida->tempo),
              Point(cfg::largura / 2, 216), 0.7, branco, true);
        // TOP 3: a linha do jogador desta partida fica em amarelo
        texto(tela, "TOP 3", Point(cfg::largura / 2, 256), 0.75, laranja, true);
        const auto& lista = ranking.posicoes();
        for (int i = 0; i < cfg::tamanhoRanking; ++i) {
            const int y = 292 + i * 32;
            const Scalar cor = i == posicaoRanking ? amarelo : branco;
            texto(tela, to_string(i + 1) + "o", Point(330, y), 0.65, cor);
            if (i < int(lista.size())) {
                texto(tela, lista[i].nome, Point(380, y), 0.65, cor);
                const string pts = to_string(lista[i].pontos);
                texto(tela, pts, Point(630 - cv::getTextSize(pts, cv::FONT_HERSHEY_DUPLEX, 0.65, 1, nullptr).width, y), 0.65, cor);
            } else {
                texto(tela, "---", Point(380, y), 0.65, cinza);
            }
        }
        texto(tela, "ENTER  jogar de novo      ESC  menu", Point(cfg::largura / 2, 420), 0.6, azulClaro, true);
    }

    // desenharTeste(): tela "Testar deteccao": video espelhado em tamanho grande, se o rosto
    // foi detectado e quanto da largura da imagem ja foi percorrida com deteccao (barra verde).
    void desenharTeste(Mat& tela, const Detector& detector, bool rostoVisivel) const {
        tela.setTo(Scalar(20, 12, 12));
        const Rect video(120, 0, 720, 540);   // 4:3 centralizado
        if (!detector.previa.empty()) cv::resize(detector.previa, tela(video), video.size());
        const double cobertura = maiorX >= menorX ? (maiorX - menorX) * 100 : 0;
        if (maiorX >= menorX)
            cv::rectangle(tela, Rect(video.x + int(menorX * video.width), 515, max(2, int((maiorX - menorX) * video.width)), 8), verde, cv::FILLED);
        painel(tela, Rect(130, 10, 700, 92));
        texto(tela, "TESTE DA DETECCAO (imagem espelhada)   Camera " + to_string(cameraAtual) + " - C: trocar",
              Point(145, 38), 0.62, amarelo);
        // mostra tambem COMO o rosto foi achado (frente, perfil, rastreio ou memoria)
        texto(tela, rostoVisivel ? "Rosto detectado (" + detector.metodo + ")" : "Rosto NAO detectado", Point(145, 64), 0.56,
              rostoVisivel ? verde : vermelho);
        texto(tela, "Area percorrida com deteccao: " + to_string(int(cobertura)) + "% da largura   ESC: menu",
              Point(145, 90), 0.52, branco);
        if (rostoVisivel)   // onde a nave ficaria (sem calibrar: centro da imagem = centro da tela)
            nave.desenhar(tela, Point(int(clamp(cfg::largura * (0.5 + (detector.centro - 0.5) * 2.4), 36.0, cfg::largura - 36.0)), 470));
    }
};
