// ============================================================================
// Arquivo: Laser.h
// O que e: um tiro da nave.
// Como funciona: a Partida cria um Laser a cada 0,2 s e, a cada quadro, faz
//                y -= velocidade * dt (sobe) e x += vx * dt (so no tiro triplo).
// ============================================================================
#pragma once

struct Laser {
    double x, y;      // posicao do centro do tiro na tela
    double vx = 0;    // velocidade para o lado: 0 = reto; +-170 = diagonais do tiro triplo
};
