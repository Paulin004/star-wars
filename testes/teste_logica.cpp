// Testes automaticos das regras do Star Wars (sem webcam e sem janela).
// Compilar (na pasta testes): g++ -std=c++17 -Wall -Wextra teste_logica.cpp -o teste_logica.exe
#include "../Partida.h"
#include "../Recorde.h"
#include <cstdio>
#include <iostream>

using namespace std;

static int falhas = 0;
static void verificar(bool ok, const string& nome) {
    cout << (ok ? "[OK]    " : "[FALHA] ") << nome << '\n';
    if (!ok) ++falhas;
}

// Mascara redonda de diametro d (substitui o PNG nos testes).
static Mascara circulo(int d) {
    Mascara m;
    m.largura = m.altura = d;
    m.alfa.resize(size_t(d) * d);
    for (int y = 0; y < d; ++y)
        for (int x = 0; x < d; ++x) {
            const double dx = x - d / 2.0 + 0.5, dy = y - d / 2.0 + 0.5;
            m.alfa[size_t(y) * d + x] = dx * dx + dy * dy <= d * d / 4.0 ? 255 : 0;
        }
    return m;
}

int main() {
    const Mascara nave = circulo(60), reto = circulo(70), zigue = circulo(80), resistente = circulo(110);

    {   // Colisao por pixel: os cantos transparentes nao contam.
        verificar(colidem(reto, 100, 100, nave, 150, 100), "circulos sobrepostos colidem");
        verificar(!colidem(reto, 100, 100, nave, 100 + 58, 100 + 58), "so as caixas se tocam (cantos): nao colide");
        verificar(tocaRetangulo(reto, 100, 100, {98, 90, 5, 22}), "laser no centro acerta");
        verificar(!tocaRetangulo(reto, 100, 100, {140, 90, 5, 22}), "laser fora do asteroide nao acerta");
    }
    {   // Tiro automatico: 5 por segundo, sem precisar de comando.
        Partida p(nave, reto, zigue, resistente, 1);
        for (int i = 0; i < 30; ++i) p.avancar(0.02, cfg::largura / 2.0);   // 0,6 s (nenhum tiro saiu da tela ainda)
        verificar(p.tiros.size() >= 3 && p.tiros.size() <= 4, "tiro automatico: um tiro a cada 0,2 s sem comando");
    }
    {   // A nave so anda na horizontal e segue o alvo.
        Partida p(nave, reto, zigue, resistente, 1);
        for (int i = 0; i < 50; ++i) p.avancar(0.02, 800);
        verificar(abs(p.naveX - 800) < 5, "nave chega no lado pedido pela cabeca");
        for (int i = 0; i < 50; ++i) p.avancar(0.02, -500);
        verificar(p.naveX >= cfg::margemNave, "nave nao sai da tela");
    }
    {   // Asteroide reto desce sem mudar de x.
        Partida p(nave, reto, zigue, resistente, 1);
        Asteroide a = p.criar(TipoAsteroide::Reto, 300);
        for (int i = 0; i < 30; ++i) a.mover(0.02);
        verificar(a.x == 300 && a.y > 0, "asteroide reto: desce em linha reta");
    }
    {   // Zigue-zague: oscila em torno da base, dentro da amplitude.
        Partida p(nave, reto, zigue, resistente, 1);
        Asteroide a = p.criar(TipoAsteroide::ZigueZague, 480);
        a.amplitude = 100; a.frequencia = 0.5; a.fase = 0;
        double menor = 1e9, maior = -1e9;
        for (int i = 0; i < 150; ++i) { a.mover(0.02); menor = min(menor, a.x); maior = max(maior, a.x); }
        verificar(menor < 400 && maior > 560 && menor >= 380 && maior <= 580, "zigue-zague: vai e volta 100 px para cada lado");
    }
    {   // Pontuacao por tipo e resistencia.
        Partida p(nave, reto, zigue, resistente, 1);
        p.asteroides.push_back(p.criar(TipoAsteroide::Resistente, 480));
        p.asteroides.back().y = 250;
        int acertos = 0, destruidos = 0;
        for (int i = 0; i < 200 && p.asteroides.size(); ++i) {
            Eventos ev = p.avancar(0.01, 480);
            acertos += ev.acertosResistente; destruidos += ev.destruidos;
            p.asteroides.erase(remove_if(p.asteroides.begin(), p.asteroides.end(),
                [](const Asteroide& a) { return a.tipo != TipoAsteroide::Resistente; }), p.asteroides.end());
        }
        verificar(acertos == 2 && destruidos == 1, "resistente: aguenta 2 tiros e quebra no 3o");
        verificar(p.pontos == 3, "resistente vale 3 pontos");
        verificar(!p.explosoes.empty(), "asteroide destruido gera explosao");
    }
    {
        Partida p(nave, reto, zigue, resistente, 1);
        Asteroide r = p.criar(TipoAsteroide::Reto, 0), z = p.criar(TipoAsteroide::ZigueZague, 0);
        verificar(r.pontos() == 1 && z.pontos() == 2 && r.vida == 1 && z.vida == 1, "reto vale 1, zigue-zague vale 2");
    }
    {   // Batida termina a partida.
        Partida p(nave, reto, zigue, resistente, 1);
        Asteroide a = p.criar(TipoAsteroide::Reto, 480 + 60);   // de lado: fora da linha do laser
        a.y = cfg::naveY - 10;
        p.asteroides.push_back(a);
        Eventos ev = p.avancar(0.001, 480);
        verificar(ev.bateu && p.perdeu, "asteroide encostou na nave: fim de partida");
    }
    {   // Tipos liberados pela pontuacao.
        Partida p(nave, reto, zigue, resistente, 7);
        int z = 0, r = 0;
        for (int i = 0; i < 500; ++i) if (p.sortearTipo() != TipoAsteroide::Reto) ++z;
        p.pontos = 20;
        for (int i = 0; i < 1000; ++i) { TipoAsteroide t = p.sortearTipo(); if (t == TipoAsteroide::Resistente) ++r; if (t == TipoAsteroide::ZigueZague) ++z; }
        verificar(z > 0 && r > 100 && r < 260, "inicio so retos; depois aparecem zigue-zague e resistentes");
        Partida q(nave, reto, zigue, resistente, 7);
        bool soRetos = true;
        for (int i = 0; i < 300; ++i) if (q.sortearTipo() != TipoAsteroide::Reto) soRetos = false;
        verificar(soRetos, "com menos de 5 pontos so caem asteroides retos");
    }
    {   // Zigue-zague nasce dentro da tela.
        Partida p(nave, reto, zigue, resistente, 3);
        p.pontos = 10;
        bool dentro = true;
        for (int i = 0; i < 400; ++i) {
            p.criarAsteroide();
            const Asteroide& a = p.asteroides.back();
            if (a.tipo == TipoAsteroide::ZigueZague &&
                (a.xBase - a.amplitude < 0 || a.xBase + a.amplitude > cfg::largura)) dentro = false;
        }
        verificar(dentro, "zigue-zague nunca sai da tela");
    }
    {   // Recorde.
        const string arq = "recorde_teste.tmp";
        { ofstream(arq) << 4 << '\n'; }
        Recorde r(arq);
        verificar(r.valor() == 4 && !r.atualizar(3) && r.atualizar(9) && Recorde(arq).valor() == 9,
                  "recorde: le, so atualiza quando supera e salva");
        remove(arq.c_str());
        Recorde semPasta("pasta_que_nao_existe/recorde.txt");
        verificar(semPasta.atualizar(5) && semPasta.valor() == 5, "sem conseguir gravar, o jogo nao fecha");
    }
    {   // Simulacao: jogador parado no meio x jogador que segue os asteroides.
        auto jogar = [&](bool segue, unsigned semente) {
            Partida p(nave, reto, zigue, resistente, semente);
            while (!p.perdeu && p.tempo < 300) {
                double alvo = cfg::largura / 2.0;
                if (segue && !p.asteroides.empty()) {
                    const Asteroide* perto = &p.asteroides[0];
                    for (const auto& a : p.asteroides) if (a.y > perto->y) perto = &a;
                    alvo = perto->x;
                }
                p.avancar(1.0 / 60, alvo);
            }
            return p;
        };
        double tParado = 0, tSegue = 0, pSegue = 0;
        for (unsigned s = 1; s <= 20; ++s) { tParado += jogar(false, s).tempo; Partida q = jogar(true, s); tSegue += q.tempo; pSegue += q.pontos; }
        cout << "        media: parado no meio sobrevive " << tParado / 20 << " s | perseguindo asteroides "
                  << tSegue / 20 << " s e " << pSegue / 20 << " pontos\n";
        verificar(tParado / 20 < 120, "ficar parado nao garante vitoria");
    }
    cout << (falhas ? "\nHA FALHAS: " + to_string(falhas) : string("\nTodos os testes passaram.")) << '\n';
    return falhas ? 1 : 0;
}
