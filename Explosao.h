// Star Wars - animacao de explosao (so tempo e posicao; o desenho fica no Jogo).
#pragma once

struct Explosao {
    double x, y, tempo = 0, escala = 1;
    bool terminou() const { return tempo > 0.6; }
};
