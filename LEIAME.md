# Star Wars

Nave controlada pela cabeça: mova a cabeça para a esquerda ou para a direita e a nave vai junto. Ela atira sozinha, sem parar. Destrua os asteroides e não deixe nenhum encostar na nave.

| Asteroide | Movimento | Tiros | Pontos | Aparece a partir de |
|---|---|---|---|---|
| Magenta (reto) | linha reta | 1 | 1 | início |
| Lilás (zigue-zague) | vai e volta | 1 | 2 | 5 pontos |
| Vermelho (resistente) | reto e lento | 3 | 3 | 15 pontos |

## Jogar
- **Neste PC:** dê dois cliques em `jogar.cmd`.
- **Em outro PC:** rode `empacotar.bat` e copie a pasta `dist\StarWars` inteira. Depois é só abrir `StarWars.exe`, sem precisar instalar o MSYS2.
- **No menu:** use as setas ↑/↓ para escolher, Enter para confirmar e Esc para sair. "Testar detecção" mostra a câmera espelhada e quanto da largura foi percorrida com o rosto detectado.

## Compilar
- `compilar_e_testar.bat`: roda os testes da lógica, compila o `StarWars.exe` a partir do `main.cpp` e verifica sem webcam. O log fica em `scripts\log_compilacao.txt`.
- **VS Code:** copie os arquivos de `config_vscode\` para `.vscode\` e compile com Ctrl+Shift+B.

## Arquivos
- `main.cpp`: abre a janela e a webcam e roda o laço principal.
- **Um `.h` por classe:**
  - `Jogo.h`: menu, fases e telas;
  - `Partida.h`: regras;
  - `Asteroide.h`, `Laser.h` e `Explosao.h`;
  - `Colisao.h`: colisão por pixel;
  - `Recorde.h`;
  - `Detector.h`: base do professor;
  - `Sprite.h` e `Som.h`;
  - `Desenho.h`: cores e textos;
  - `Config.h`: constantes.
- `testes/teste_logica.cpp`: 21 testes automáticos das regras. Não usa webcam nem janela.
- `UML.md`: diagrama de classes, o arquivo de cada classe e os algoritmos.
- `Anotacoes_Star_Wars.txt`: diário do projeto. **Atualize a cada mudança.**
- `assets/`: céu, nave e asteroides (PNG transparentes), sons `.wav` e o classificador Haar.
- `artes_originais/`: artes geradas com IA, como foram entregues.
- `versao_anterior/`: primeira versão do jogo, guardada como histórico.
- `scripts/`: scripts de compilar e empacotar, mais os logs.
