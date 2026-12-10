// ============================================================================
// Arquivo: Asteroide.h
// O que e: um asteroide e os seus tres tipos.
// Como funciona: todos descem com y += velocidade * dt. O zigue-zague tambem
//                balanca para os lados com uma funcao seno. Os disparados pela
//                nave-mae andam na diagonal (x += vx * dt), mirados na nave.
//   - Reto:        desce reto, 1 tiro, vale 1 ponto.
//   - ZigueZague:  x = xBase + amplitude * sen(2*PI*frequencia*tempo + fase), vale 2 pontos.
//   - Resistente:  aguenta 3 tiros, vale 3 pontos.
// ============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include "Config.h"

using namespace std;

enum class TipoAsteroide { Reto = 0, ZigueZague = 1, Resistente = 2 };

struct Asteroide {
    TipoAsteroide tipo = TipoAsteroide::Reto;
    double x = 0, y = 0;         // centro atual
    double xBase = 0;            // centro do zigue-zague
    double amplitude = 0;        // px para cada lado (zigue-zague)
    double frequencia = 0;       // oscilacoes por segundo (zigue-zague)
    double fase = 0;             // ponto de partida da onda (cada um comeca diferente)
    double velocidade = 0;       // px/s para baixo
    double tempo = 0;            // tempo de vida
    int vida = 1;                // tiros que ainda aguenta
    double piscar = 0;           // segundos de brilho apos levar tiro
    double vx = 0;               // velocidade para o lado (so os disparados pela nave-mae)
    bool disparado = false;      // true = foi disparado pela nave-mae (nao fica lento na calmaria)

    // pontos(): quanto vale destruir este asteroide (1, 2 ou 3), antes do combo.
    int pontos() const { return tipo == TipoAsteroide::Reto ? 1 : tipo == TipoAsteroide::ZigueZague ? 2 : 3; }

    // mover(): chamado a cada quadro pela Partida.
    void mover(double dt) {
        tempo += dt;
        // 1) Desce: velocidade (px/s) * dt (s) = quantos pixels andou neste quadro.
        y += velocidade * dt;
        x += vx * dt;   // so os disparados pela nave-mae tem vx diferente de 0
        // 2) Zigue-zague: o seno vai de -1 a 1, entao x balanca entre xBase - amplitude e xBase + amplitude.
        if (tipo == TipoAsteroide::ZigueZague)
            x = xBase + amplitude * sin(2 * cfg::PI * frequencia * tempo + fase);
        // 3) Diminui o tempo do brilho de "levou tiro" (nunca fica negativo).
        piscar = max(0.0, piscar - dt);
    }
};
