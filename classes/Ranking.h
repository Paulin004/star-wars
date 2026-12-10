// ============================================================================
// Arquivo: Ranking.h
// O que e: o TOP 3 (nome + pontos), guardado no arquivo ranking.txt (pasta do jogo).
// Formato do arquivo: uma linha por jogador, "nome;pontos", do melhor para o pior.
// Como funciona: le o arquivo ao abrir o jogo (ifstream). No fim de uma partida que
//                entra no top 3, o jogador digita o nome e o arquivo e gravado de
//                novo (ofstream). O recorde e o 1o colocado.
// ============================================================================
#pragma once
#include <algorithm>
#include <fstream>
#include <string>
#include <vector>
#include "Config.h"

using namespace std;

// Uma posicao do ranking.
struct Colocacao {
    string nome;
    int pontos = 0;
};

class Ranking {
    vector<Colocacao> lista;   // do melhor para o pior (no maximo 3)
    string caminho;            // caminho do ranking.txt

    // salvar(): grava a lista inteira no arquivo (ofstream apaga o conteudo antigo).
    void salvar() const {
        ofstream saida(caminho);
        for (const Colocacao& c : lista) saida << c.nome << ';' << c.pontos << '\n';
    }

public:
    // Construtor: le o ranking salvo. Se o arquivo nao existir (primeira vez), comeca vazio.
    explicit Ranking(string arquivo) : caminho(move(arquivo)) {
        ifstream entrada(caminho);
        string linha;
        // 1) Le linha por linha: "nome;pontos".
        while (getline(entrada, linha) && int(lista.size()) < cfg::tamanhoRanking) {
            const size_t sep = linha.rfind(';');
            if (sep == string::npos) continue;   // linha estragada: ignora
            Colocacao c;
            c.nome = linha.substr(0, sep);
            // 2) Converte o texto depois do ';' em numero (stoi); se nao for numero, ignora a linha.
            try { c.pontos = stoi(linha.substr(sep + 1)); } catch (...) { continue; }
            if (c.pontos > 0) lista.push_back(c);
        }
        // 3) Garante a ordem do maior para o menor.
        sort(lista.begin(), lista.end(), [](const Colocacao& a, const Colocacao& b) { return a.pontos > b.pontos; });
    }

    // recorde(): pontos do 1o colocado (0 se o ranking esta vazio).
    int recorde() const { return lista.empty() ? 0 : lista[0].pontos; }

    // posicoes(): a lista para desenhar na tela.
    const vector<Colocacao>& posicoes() const { return lista; }

    // entraNoTop(): esses pontos entram no top 3? (sobra vaga, ou passa o ultimo colocado)
    bool entraNoTop(int pontos) const {
        if (pontos <= 0) return false;
        return int(lista.size()) < cfg::tamanhoRanking || pontos > lista.back().pontos;
    }

    // adicionar(): coloca o jogador na posicao certa, corta para 3 e grava o arquivo.
    // Retorna a posicao (0 = 1o lugar) ou -1 se nao entrou.
    int adicionar(const string& nome, int pontos) {
        if (!entraNoTop(pontos)) return -1;
        // 1) Acha a primeira posicao com menos pontos (empate: quem chegou antes fica na frente).
        int pos = 0;
        while (pos < int(lista.size()) && lista[pos].pontos >= pontos) ++pos;
        // 2) Insere ali e corta o que passou do top 3.
        lista.insert(lista.begin() + pos, Colocacao{nome.empty() ? "JOGADOR" : nome, pontos});
        if (int(lista.size()) > cfg::tamanhoRanking) lista.resize(cfg::tamanhoRanking);
        // 3) Grava no ranking.txt.
        salvar();
        return pos;
    }
};
