// Star Wars - os tres tipos de asteroide e como cada um se move.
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
    double fase = 0;
    double velocidade = 0;       // px/s para baixo
    double tempo = 0;            // tempo de vida
    int vida = 1;                // tiros que ainda aguenta
    double piscar = 0;           // segundos de brilho apos levar tiro

    int pontos() const { return tipo == TipoAsteroide::Reto ? 1 : tipo == TipoAsteroide::ZigueZague ? 2 : 3; }
    void mover(double dt) {
        tempo += dt;
        y += velocidade * dt;
        if (tipo == TipoAsteroide::ZigueZague)
            x = xBase + amplitude * sin(2 * cfg::PI * frequencia * tempo + fase);
        piscar = max(0.0, piscar - dt);
    }
};
