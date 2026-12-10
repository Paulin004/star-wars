// ============================================================================
// Arquivo: Som.h
// O que e: efeitos sonoros (.wav) tocados pelo SDL.
// Sons: explosao (asteroide destruido), acerto (tiro no resistente), vida (perdeu
//       uma vida), recorde (novo recorde), fim (fim de partida), powerup (pegou item),
//       alerta (sirene da nave-mae), combo (multiplicador subiu), terra (a Terra explodiu),
//       disparo (a nave-mae disparou um asteroide).
// Como funciona: carrega todos os .wav na memoria uma vez; para tocar, manda os
//                dados do som para a fila da placa de som.
// ============================================================================
#pragma once
#include <map>
#include <string>
#include <SDL2/SDL.h>

using namespace std;

class Som {
    struct Efeito { Uint8* dados = nullptr; Uint32 tamanho = 0; };   // um .wav carregado
    SDL_AudioDeviceID dispositivo = 0;   // a saida de audio (placa de som)
    map<string, Efeito> efeitos;         // nome do som -> dados do .wav
public:
    // carregar(): abre o audio e le os .wav da pasta assets/sons. Retorna quantos sons carregou.
    int carregar(const string& pasta) {
        // 1) Liga o audio do SDL (se falhar, o jogo roda sem som).
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) return 0;
        for (const char* nome : {"explosao", "acerto", "fim", "recorde", "vida", "powerup", "alerta", "combo", "terra", "disparo"}) {
            SDL_AudioSpec formato;
            Efeito e;
            // 2) Le o arquivo .wav para a memoria (se faltar algum, so pula esse som).
            if (!SDL_LoadWAV((pasta + nome + ".wav").c_str(), &formato, &e.dados, &e.tamanho)) continue;
            // 3) Abre a placa de som uma vez, no formato dos .wav (todos tem o mesmo formato).
            if (!dispositivo) dispositivo = SDL_OpenAudioDevice(nullptr, 0, &formato, nullptr, 0);
            efeitos[nome] = e;
        }
        // 4) Tira a placa de som da pausa: a partir daqui, o que entrar na fila toca.
        if (dispositivo) SDL_PauseAudioDevice(dispositivo, 0);
        return dispositivo ? int(efeitos.size()) : 0;
    }

    // tocar(): toca um som pelo nome. interromper = true corta o som que estava tocando.
    void tocar(const string& nome, bool interromper = true) {
        const auto it = efeitos.find(nome);
        if (!dispositivo || it == efeitos.end()) return;
        if (interromper) SDL_ClearQueuedAudio(dispositivo);
        SDL_QueueAudio(dispositivo, it->second.dados, it->second.tamanho);
    }

    // Destrutor: fecha a placa de som e libera a memoria dos .wav.
    ~Som() {
        if (dispositivo) SDL_CloseAudioDevice(dispositivo);
        for (auto& par : efeitos) SDL_FreeWAV(par.second.dados);
    }
};
