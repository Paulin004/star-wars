// ============================================================================
// Arquivo: Ovni.h
// O que e: o chefao do jogo, a NAVE-MAE alienigena.
// Como funciona:
//   - Ela desce do topo ate a altura cfg::ovniY e fica la, balancando para os lados
//     com um seno (x = meio + amplitude * sen(...)) e subindo/descendo um pouco.
//   - De tempos em tempos ela DISPARA UM ASTEROIDE mirado na nave do jogador
//     (a direcao e calculada na hora do disparo; depois ele segue em linha reta, devagar).
//   - Quanto menos vida ela tem, mais rapido dispara.
//   - Cada nova nave-mae vem com mais vida que a anterior (a Partida passa a vida no construtor).
// As colisoes (laser x nave-mae) ficam na Partida; os asteroides disparados sao
// asteroides normais (laser, nave e Terra funcionam igual).
// ============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include "Asteroide.h"
#include "Config.h"

using namespace std;

struct Ovni {
    double x = cfg::largura / 2.0, y = -70;   // comeca acima da tela
    double tempo = 0;                         // tempo desde que apareceu
    int vidaMax = cfg::vidaOvni;              // vida cheia desta nave-mae (aumenta a cada nova)
    int vida = cfg::vidaOvni;                 // tiros que ainda aguenta
    double piscar = 0;                        // brilho de "levou tiro"
    double recarga = 2.5;                     // segundos ate o proximo disparo (o primeiro demora mais)
    bool desceu = false;                      // ja chegou na altura de combate?
    double tempoNoAlto = 0;                   // tempo desde que chegou (usado no balanco)

    // Construtor: cria a nave-mae com 'vidaInicial' de vida.
    explicit Ovni(int vidaInicial = cfg::vidaOvni) : vidaMax(vidaInicial), vida(vidaInicial) {}

    // chegou(): ja terminou de descer?
    bool chegou() const { return desceu; }

    // intervaloTiro(): com vida cheia dispara a cada 1,8 s; quase destruida, a cada 1,0 s.
    double intervaloTiro() const { return 1.0 + 0.8 * double(vida) / vidaMax; }

    // mover(): desce ate a altura certa e depois fica balancando.
    void mover(double dt) {
        tempo += dt;
        piscar = max(0.0, piscar - dt);
        if (!desceu) {   // ainda descendo
            y = min(double(cfg::ovniY), y + 70 * dt);
            desceu = y >= cfg::ovniY;
            return;
        }
        tempoNoAlto += dt;
        // 1) Para os lados: seno de amplitude 300 px (vai de 180 a 780 na tela). Comeca no meio.
        x = cfg::largura / 2.0 + 300 * sin(2 * cfg::PI * 0.11 * tempoNoAlto);
        // 2) Sobe e desce um pouquinho (flutuando).
        y = cfg::ovniY + 8 * sin(2.3 * tempoNoAlto);
    }

    // disparar(): diminui a recarga; quando chega a zero, prepara o asteroide 'a' (ja criado pela
    // Partida, com tipo e tamanho) saindo de baixo do disco e mirado em (alvoX, alvoY).
    // Retorna true se disparou.
    bool disparar(double dt, double alvoX, double alvoY, Asteroide& a) {
        if (!chegou()) return false;
        recarga -= dt;
        if (recarga > 0) return false;
        recarga = intervaloTiro();
        // Direcao ate o alvo: vetor (dx, dy) dividido pelo tamanho -> vetor de tamanho 1,
        // vezes a velocidade. vy vira a "velocidade" (para baixo) e vx anda para o lado.
        a.x = a.xBase = x;
        a.y = y + 45;
        const double dx = alvoX - a.x, dy = alvoY - a.y;
        const double tamanho = max(1.0, sqrt(dx * dx + dy * dy));
        a.vx = dx / tamanho * cfg::velocidadeDisparo;
        a.velocidade = dy / tamanho * cfg::velocidadeDisparo;
        a.disparado = true;
        return true;
    }
};
