# Diagrama de classes — Star Wars

```mermaid
classDiagram
    direction LR
    Jogo *-- Sprite : nave e asteroides
    Jogo *-- Recorde
    Jogo o-- Som
    Jogo *-- Partida
    Jogo ..> Detector : le o centro do rosto
    Partida *-- Asteroide
    Partida *-- Laser
    Partida *-- Explosao
    Partida ..> Mascara : colisao por pixel
    Partida ..> Eventos : produz
    Sprite *-- Mascara
    Asteroide ..> TipoAsteroide

    class Jogo {
        -fase : Fase
        -opcao : int
        -neutro : double
        -novoRecorde : bool
        +teclar(tecla, cameraOk) bool
        +teclado(lado, dt)
        +atualizar(dt, rostoVisivel, centro)
        +desenhar(tela, detector, rostoVisivel)
        -desenharMenu(tela)
        -desenharFim(tela)
        -desenharTeste(tela, detector, rostoVisivel)
        -desenharPartida(tela)
        -desenharExplosao(tela, explosao)
    }
    class Partida {
        +naveX : double
        +pontos : int
        +tempo : double
        +perdeu : bool
        +avancar(dt, alvoX) Eventos
        +criarAsteroide()
        +sortearTipo() TipoAsteroide
        +avancarExplosoes(dt)
    }
    class Asteroide {
        +tipo : TipoAsteroide
        +x, y : double
        +xBase, amplitude, frequencia, fase : double
        +velocidade : double
        +vida : int
        +pontos() int
        +mover(dt)
    }
    class Laser {
        +x, y : double
    }
    class Explosao {
        +x, y, tempo, escala : double
        +terminou() bool
    }
    class Eventos {
        +destruidos : int
        +acertosResistente : int
        +bateu : bool
    }
    class Mascara {
        +largura, altura : int
        +alfa : vector~uint8~
        +opaco(x, y) bool
    }
    class Sprite {
        -pixels : cv::Mat
        +mascara : Mascara
        +desenhar(tela, centro, brilho)
    }
    class Detector {
        -cascata : cv::CascadeClassifier
        +previa : cv::Mat
        +rosto : cv::Rect
        +centro : double
        +ler(quadro) bool
    }
    class Recorde {
        -maior : int
        -caminho : string
        +valor() int
        +atualizar(pontos) bool
    }
    class Som {
        -dispositivo : SDL_AudioDeviceID
        +carregar(pasta) int
        +tocar(nome, interromper)
    }
    class TipoAsteroide {
        <<enumeration>>
        Reto
        ZigueZague
        Resistente
    }
```

Funções livres em `Colisao.h`: `colidem()` (máscara com máscara) e `tocaRetangulo()` (laser com máscara).

## Onde está cada classe

| Arquivo | Conteúdo |
|---|---|
| `main.cpp` | Abre a janela e a webcam e roda o laço principal. |
| `Jogo.h` | Classe `Jogo`: menu, fases, teclas e desenho das telas. |
| `Partida.h` | Classe `Partida`: as regras e a struct `Eventos`. |
| `Asteroide.h` | `Asteroide` e `TipoAsteroide`. |
| `Laser.h` | `Laser`. |
| `Explosao.h` | `Explosao`. |
| `Colisao.h` | `Mascara`, `Retangulo`, `colidem()` e `tocaRetangulo()`. |
| `Recorde.h` | `Recorde`. |
| `Detector.h` | `Detector`, com base no código do professor. |
| `Sprite.h` | `Sprite`. |
| `Som.h` | `Som`. |
| `Desenho.h` | Cores e as funções `texto()`, `painel()` e `relogio()`. |
| `Config.h` | Constantes: tamanho da tela, posição da nave e tiro. |
| `testes/teste_logica.cpp` | 21 testes automáticos das regras. |

## Algoritmos (para a apresentação)

1. **Detecção (base: `facedetect_simple.cpp` do professor).** O quadro da webcam é reduzido pela metade (`INTER_LINEAR_EXACT`), espelhado (`flip`), convertido para cinza e equalizado. Depois passa pelo `detectMultiScale(1.3, 2, CASCADE_SCALE_IMAGE, 40×40)`. A adaptação do grupo é usar só o maior rosto e calcular o seu centro horizontal (0 a 1).
2. **Calibração.** São 20 leituras seguidas com rosto. A média dos centros vira a posição neutra.
3. **Controle.** `alvo = largura × (0,5 + (centro − neutro) × 2,4)`. A nave se aproxima do alvo com suavização exponencial (`1 − e^(−14·dt)`), o que tira o tremor do detector. Ela só anda na horizontal.
4. **Tiro automático.** Um laser a cada 0,2 s, subindo a 610 px/s.
5. **Asteroides.**
   - **Reto:** desce em linha reta e vale 1 ponto.
   - **Zigue-zague:** `x = xBase + amplitude × sen(2π·f·t + fase)`, com amplitude de 80 a 150 px e frequência de 0,45 a 0,85 Hz. Vale 2 pontos. Ele entra e sai da linha do laser.
   - **Resistente:** aguenta 3 tiros, pisca a cada acerto, mostra a vida em bolinhas e vale 3 pontos.

   Os tipos são liberados pela pontuação: zigue-zague a partir de 5 pontos e resistente a partir de 15. A velocidade e a frequência dos asteroides aumentam com os pontos.
6. **Colisão por pixel.** Cada sprite guarda o canal alfa do PNG (uma `Mascara`). Só há colisão se um pixel opaco do asteroide coincidir com um pixel opaco da nave ou do laser. Assim, os cantos transparentes não contam.
7. **Fim.** Na primeira batida a nave explode (1,2 s de animação mais som) e aparece a tela de fim. O recorde é salvo em `recorde.txt`, na pasta do jogo.
