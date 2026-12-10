// ============================================================================
// Arquivo: Colisao.h
// O que e: colisao "por pixel" usando o canal alfa (transparencia) dos PNGs.
// Por que: se usassemos so o retangulo da imagem, os cantos transparentes
//          tambem bateriam. Aqui so conta quando um pixel VISIVEL encosta em outro.
// Ideia: so precisa testar a area onde os dois retangulos se sobrepoem.
// ============================================================================
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

using namespace std;

// Mascara: o canal alfa do PNG ja redimensionado (0 = transparente, 255 = opaco).
struct Mascara {
    int largura = 0, altura = 0;
    vector<uint8_t> alfa;   // um valor por pixel, linha por linha

    // opaco(): o pixel (x, y) e visivel? (alfa > 120). Fora da imagem conta como transparente.
    bool opaco(int x, int y) const {
        return x >= 0 && y >= 0 && x < largura && y < altura && alfa[size_t(y) * largura + x] > 120;
    }
};

// Retangulo simples (usado para o laser e para os itens).
struct Retangulo { int x, y, w, h; };

// tocaRetangulo(): o retangulo r (coordenadas da tela) encosta em algum pixel opaco
// da mascara m centrada em (cx, cy)? Usado para laser x asteroide e item x nave.
inline bool tocaRetangulo(const Mascara& m, int cx, int cy, const Retangulo& r) {
    // 1) Canto superior esquerdo da imagem na tela.
    const int x0 = cx - m.largura / 2, y0 = cy - m.altura / 2;
    // 2) Area onde o retangulo e a imagem se sobrepoem (se nao houver, os lacos nao rodam).
    const int ax = max(r.x, x0), bx = min(r.x + r.w, x0 + m.largura);
    const int ay = max(r.y, y0), by = min(r.y + r.h, y0 + m.altura);
    // 3) Procura um pixel opaco dentro dessa area.
    for (int y = ay; y < by; ++y)
        for (int x = ax; x < bx; ++x)
            if (m.opaco(x - x0, y - y0)) return true;
    return false;
}

// colidem(): duas imagens se tocam se algum pixel opaco das duas ocupa o mesmo lugar.
// Usado para asteroide x nave.
inline bool colidem(const Mascara& a, int ax, int ay, const Mascara& b, int bx, int by) {
    // 1) Canto superior esquerdo de cada imagem na tela.
    const int a0x = ax - a.largura / 2, a0y = ay - a.altura / 2;
    const int b0x = bx - b.largura / 2, b0y = by - b.altura / 2;
    // 2) Area de sobreposicao dos dois retangulos.
    const int x1 = max(a0x, b0x), x2 = min(a0x + a.largura, b0x + b.largura);
    const int y1 = max(a0y, b0y), y2 = min(a0y + a.altura, b0y + b.altura);
    // 3) Bateu se, no mesmo ponto da tela, os dois pixels forem opacos.
    for (int y = y1; y < y2; ++y)
        for (int x = x1; x < x2; ++x)
            if (a.opaco(x - a0x, y - a0y) && b.opaco(x - b0x, y - b0y)) return true;
    return false;
}
