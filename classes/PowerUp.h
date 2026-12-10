// ============================================================================
// Arquivo: PowerUp.h
// O que e: os itens que caem do ceu (coracao, tiro triplo e escudo).
// Como funciona: o item desce em linha reta; se encostar na nave, a Partida
//                aplica o poder (Partida::aplicar). O desenho fica no Jogo.
// ============================================================================
#pragma once
#include "Config.h"

// Os tres tipos de item.
enum class TipoPowerUp { Vida = 0, TiroTriplo = 1, Escudo = 2 };

struct PowerUp {
    TipoPowerUp tipo = TipoPowerUp::Vida;
    double x = 0, y = 0;   // centro do item
    double tempo = 0;      // tempo de vida (usado para o item pulsar na tela)

    // mover(): desce o item. Movimento = velocidade * dt (igual em qualquer computador).
    void mover(double dt) {
        tempo += dt;
        y += cfg::velocidadePowerUp * dt;
    }
};
