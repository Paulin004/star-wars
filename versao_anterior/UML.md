# Classes do Star Wise

```mermaid
classDiagram
    class Detector {
        -CascadeClassifier cascade
        +double centro
        +ler(frame) bool
    }
    class Mundo {
        +Mat fundo
        +Sprite nave
        +Sprite rochas[2]
    }
    class Sprite {
        -Mat pixels
        +desenhar(tela, posicao)
        +toca(posicao, alvo) bool
        +tocaNave(posicao, nave, centro) bool
    }
    class Partida {
        +int pontos
        +bool perdeu
        +avancar(dt, alvo, mundo)
    }
    class Rocha {
        +int x
        +double y
        +int tipo
    }
    class Laser {
        +int x
        +double y
    }
    class Recorde {
        +int valor
        +salvar(pontos)
    }
    Mundo *-- Sprite
    Partida *-- Rocha
    Partida *-- Laser
    Partida ..> Mundo
```

A função executar organiza menu, calibração, partida e fim de jogo. Ela lê o Detector, entrega a posição horizontal à Partida e atualiza o Recorde quando a pontuação supera a anterior.
