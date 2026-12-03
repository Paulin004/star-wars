// Star Wars - colisao por pixel usando o canal alfa (transparencia) dos PNGs.
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

using namespace std;

// Canal alfa do PNG ja redimensionado: colisao "por pixel", nao pelo retangulo.
struct Mascara {
    int largura = 0, altura = 0;
    vector<uint8_t> alfa;
    bool opaco(int x, int y) const {
        return x >= 0 && y >= 0 && x < largura && y < altura && alfa[size_t(y) * largura + x] > 120;
    }
};

struct Retangulo { int x, y, w, h; };

// O retangulo r (coordenadas da tela) toca algum pixel opaco da mascara centrada em (cx, cy)?
inline bool tocaRetangulo(const Mascara& m, int cx, int cy, const Retangulo& r) {
    const int x0 = cx - m.largura / 2, y0 = cy - m.altura / 2;
    const int ax = max(r.x, x0), bx = min(r.x + r.w, x0 + m.largura);
    const int ay = max(r.y, y0), by = min(r.y + r.h, y0 + m.altura);
    for (int y = ay; y < by; ++y)
        for (int x = ax; x < bx; ++x)
            if (m.opaco(x - x0, y - y0)) return true;
    return false;
}

// Duas mascaras se tocam se algum pixel opaco das duas ocupa o mesmo lugar.
inline bool colidem(const Mascara& a, int ax, int ay, const Mascara& b, int bx, int by) {
    const int a0x = ax - a.largura / 2, a0y = ay - a.altura / 2;
    const int b0x = bx - b.largura / 2, b0y = by - b.altura / 2;
    const int x1 = max(a0x, b0x), x2 = min(a0x + a.largura, b0x + b.largura);
    const int y1 = max(a0y, b0y), y2 = min(a0y + a.altura, b0y + b.altura);
    for (int y = y1; y < y2; ++y)
        for (int x = x1; x < x2; ++x)
            if (a.opaco(x - a0x, y - a0y) && b.opaco(x - b0x, y - b0y)) return true;
    return false;
}
