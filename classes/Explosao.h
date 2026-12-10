// ============================================================================
// Arquivo: Explosao.h
// O que e: uma explosao (de asteroide, da nave ou de impacto na Terra).
// Como funciona: guarda so a posicao e o tempo; o desenho fica no Jogo:
//   - desenharExplosao(): circulos que crescem e somem (0,6 s);
//   - desenharImpacto():  asteroide batendo na Terra: clarao, bola de fogo,
//                         onda de choque no chao, pedacos e fumaca (1,1 s).
// ============================================================================
#pragma once

struct Explosao {
    double x, y;          // centro da explosao
    double tempo = 0;     // segundos desde que comecou
    double escala = 1;    // tamanho (asteroide grande = explosao maior)
    bool naTerra = false; // true = impacto de asteroide na Terra (animacao diferente e mais longa)

    // duracao(): quanto tempo a animacao dura.
    double duracao() const { return naTerra ? 1.1 : 0.6; }
    // terminou(): depois da duracao, a Partida apaga a explosao.
    bool terminou() const { return tempo > duracao(); }
};
