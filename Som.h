// Star Wars - efeitos sonoros (.wav) tocados pelo SDL.
#pragma once
#include <map>
#include <string>
#include <SDL2/SDL.h>

using namespace std;

class Som {
    struct Efeito { Uint8* dados = nullptr; Uint32 tamanho = 0; };
    SDL_AudioDeviceID dispositivo = 0;
    map<string, Efeito> efeitos;
public:
    int carregar(const string& pasta) {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) return 0;
        for (const char* nome : {"explosao", "acerto", "fim", "recorde"}) {
            SDL_AudioSpec formato;
            Efeito e;
            if (!SDL_LoadWAV((pasta + nome + ".wav").c_str(), &formato, &e.dados, &e.tamanho)) continue;
            if (!dispositivo) dispositivo = SDL_OpenAudioDevice(nullptr, 0, &formato, nullptr, 0);
            efeitos[nome] = e;
        }
        if (dispositivo) SDL_PauseAudioDevice(dispositivo, 0);
        return dispositivo ? int(efeitos.size()) : 0;
    }
    void tocar(const string& nome, bool interromper = true) {
        const auto it = efeitos.find(nome);
        if (!dispositivo || it == efeitos.end()) return;
        if (interromper) SDL_ClearQueuedAudio(dispositivo);
        SDL_QueueAudio(dispositivo, it->second.dados, it->second.tamanho);
    }
    ~Som() {
        if (dispositivo) SDL_CloseAudioDevice(dispositivo);
        for (auto& par : efeitos) SDL_FreeWAV(par.second.dados);
    }
};
