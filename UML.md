# Diagrama de classes — Star Wars

![Diagrama de classes do Star Wars](UML.png)

O diagrama está no arquivo **`UML.png`**, na mesma pasta. Ele abre em qualquer visualizador de imagens, e no VS Code basta clicar no arquivo.

Legenda das setas:
- **◆ (losango cheio), composição:** a parte pertence ao todo. Exemplo: a `Partida` é dona dos asteroides.
- **◇ (losango vazio), agregação:** usa, mas não é dono. Exemplo: o `Jogo` recebe o `Som` pronto.
- **seta tracejada, dependência:** usa ou cria. Exemplo: a `Partida` usa as funções de `Colisao.h`.
- **+ e -:** membro público e privado.

Funções livres em `Colisao.h`: `colidem()` (máscara com máscara) e `tocaRetangulo()` (laser com máscara).

## Onde está cada arquivo

| Pasta / arquivo | Conteúdo |
|---|---|
| `main/main.cpp` | `jogar()` (laço principal, igual ao facedetect), `lerTeclas()`, `tempoDoQuadro()` e `autoteste()`. |
| `classes/Janela.h` | `Janela`: janela do SDL; `mostrar()` faz o papel do `imshow`. |
| `classes/Camera.h` | `Camera`: a webcam (`cv::VideoCapture`); `ler()` é o `capture >> frame`. |
| `classes/Jogo.h` | Classe `Jogo`: menu, fases, teclas, vidas e desenho das telas. |
| `classes/Partida.h` | Classe `Partida`: as regras (tiros, asteroides, pontos, vidas, colisão) e a struct `Eventos`. |
| `classes/Asteroide.h` | `Asteroide` e `TipoAsteroide`. |
| `classes/Laser.h` | `Laser`. |
| `classes/Ovni.h` | `Ovni` (nave-mãe, que dispara asteroides). |
| `classes/PowerUp.h` | `PowerUp` e `TipoPowerUp` (itens: coração, tiro triplo e escudo). |
| `classes/Explosao.h` | `Explosao`. |
| `classes/Colisao.h` | `Mascara`, `Retangulo`, `colidem()` e `tocaRetangulo()`. |
| `classes/Ranking.h` | `Ranking` e `Colocacao` (top 3 com nome, em `ranking.txt`). |
| `classes/Detector.h` | `Detector`, com base no código do professor (frente + perfil + rastreio). |
| `classes/Sprite.h` | `Sprite`. |
| `classes/Som.h` | `Som`. |
| `classes/Desenho.h` | Cores e as funções `texto()`, `painel()` e `relogio()`. |
| `classes/Config.h` | Constantes: tela, nave, tiro, vidas, itens, Terra, nave-mãe, combo e ranking. |
| `assets/` | Imagens, sons e o detector de rosto. Precisam ficar ao lado do `StarWars.exe`. |
| `outros/` | O que não entra na apresentação: testes, scripts, artes originais, versão anterior e anotações. |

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
7. **Vidas e fim.** A partida começa com 5 vidas (`cfg::vidasIniciais`). Cada asteroide que bate na Terra tira 1 vida (o chefão tira 2): a borda pisca em vermelho, a tela treme e toca um som. O jogo acaba quando as vidas chegam a zero, ou na hora, se um asteroide bater na nave. Nos dois casos a nave explode (1,2 s de animação mais som) e aparece a tela de fim, que diz o motivo. O top 3 é salvo em `ranking.txt`, na pasta do jogo (ver item 12).
8. **Itens (power-ups).** A cada 9 a 15 s (sorteado) cai um item, que desce a 125 px/s. A nave pega o item quando a máscara dela (canal alfa) encosta no quadrado do item, usando o mesmo `tocaRetangulo()` do laser.
   - **Coração:** +1 vida, até o máximo de 5. Só é sorteado se o jogador já perdeu alguma vida.
   - **Tiro triplo:** por 8 s, a nave dispara 3 lasers, o do meio reto e dois em diagonal (`vx = ±170 px/s`).
   - **Escudo:** por 10 s, aparece um círculo azul em volta da nave. Ele aguenta uma batida: o asteroide explode e o escudo acaba. Pisca nos últimos 2 s.

   Ao pegar um item, toca `powerup.wav` e aparece uma mensagem no meio da tela. O placar mostra os segundos que faltam de cada poder.
9. **Terra no fundo.** A Terra é um círculo enorme (raio de 1400 px) cujo centro fica bem abaixo da tela, então só aparece o topo, curvo. A imagem `terra.png` foi gerada por programa, com oceano, continentes, nuvens e atmosfera, e tem fundo transparente. A altura da superfície em cada coluna vem da equação do círculo: `y = cy − √(R² − (x − cx)²)` (`cfg::superficieTerra`). O asteroide bate na Terra quando o centro dele passa dessa altura.
10. **Impacto na Terra.** `desenharImpacto()` desenha a animação com OpenCV, em 1,1 s: clarão, bola de fogo subindo (meias elipses), onda de choque achatada no chão (elipse), pedaços em parábola (`y = vy·t − g·t²/2`) e fumaça. Tudo vai sumindo com `addWeighted`. Junto, a tela treme por 0,35 s, deslocando a imagem com `cv::warpAffine`.
11. **Nave-mãe alienígena (chefão).** A **primeira** aparece com 30 pontos, e cada **próxima** vem 50 pontos depois de a anterior ser destruída. Antes de cada uma, um **alerta** de 3 s: faixa vermelha piscando, com sirene, avisando "NAVE ALIENÍGENA GIGANTE DETECTADA EM ROTA PARA A TERRA".
   - A nave-mãe (classe `Ovni`, imagem `ovni.png` transparente) desce até a altura 170 e fica balançando para os lados (seno). Vale 15 pontos × combo. **Cada nova nave-mãe é mais forte:** a vida é `30 + 15 × naves já destruídas` (30, 45, 60...), e a barra mostra o número dela (NAVE-MÃE #2).
   - **Ela dispara asteroides:** a cada 1,8 s (1,0 s quando quase destruída) ela lança um asteroide **mirado na nave**. A direção é o vetor (alvo − origem) dividido pelo próprio tamanho, vezes a velocidade (130 px/s). Com isso o asteroide ganha um `vx` (anda para o lado) além da velocidade para baixo. Depois disso ele é um asteroide normal: o laser destrói e dá ponto, se acertar a nave ela explode (o escudo aguenta 1) e, se bater na Terra, tira 1 vida.
   - Do alerta até ela ser destruída (`calmaria()`), não caem asteroides normais (os que estavam na tela andam com metade da velocidade) e os itens caem 1,8× mais vezes.
   - **Desenho:** luzes da borda trocando de cor, raio verde juntando embaixo antes do disparo e fogo quando ela está danificada (`desenharFogo`: chamas numa camada separada, desfocadas com `GaussianBlur` e somadas à tela com `cv::add`). A barra "NAVE-MÃE" fica no alto da tela.
12. **Combo.** Cada asteroide destruído aumenta o combo, e cada um que bate na Terra zera. O multiplicador é `min(3, 1 + combo / 5)`: x1, x2 a partir de 5 e x3 a partir de 10. Os pontos ganhos são `pontos do asteroide × multiplicador`.
13. **Top 3 com nome (arquivo).** `Ranking` lê o `ranking.txt` (`ifstream`, uma linha `nome;pontos` por jogador) e mantém a lista ordenada. No fim da partida, se `entraNoTop()` for verdadeiro, abre a fase **Nome**: o SDL manda as letras (`SDL_TEXTINPUT`) e o jogo aceita só letras, números e espaço, até 12. Com ENTER, `adicionar()` insere o jogador na posição certa, corta a lista para 3 e grava o arquivo (`ofstream`). A tela de fim mostra o top 3 e destaca o jogador em amarelo.
14. **Pausa.** A tecla P troca entre as fases `Jogando` e `Pausado`. Na pausa, `atualizar()` não chama `avancar()`, então nada se mexe.
15. **A Terra explode (fim por vidas).** Quando as vidas acabam, a fase `Explodindo` dura 5 s em vez de 1,2 s, toca `terra.wav` e acontece, em ordem: fendas de lava se abrindo e a Terra avermelhando (`addWeighted`); um clarão branco cobrindo a tela; pedaços da Terra (quadriláteros girando em parábola) e uma onda de choque enorme; e por fim o texto "A TERRA FOI DESTRUÍDA". A tela treme forte no começo (`warpAffine`). A nave sobrevive, sozinha.
16. **Menu e qualidade da imagem.** O menu tem só 4 opções (Jogar, Como jogar, Testar detecção, Sair). As explicações ficam na tela **Como jogar** (fase `ComoJogar`). O jogo desenha em 960×540. Quando a janela é aumentada (F11 = tela cheia), o SDL amplia a imagem com suavização (`SDL_HINT_RENDER_SCALE_QUALITY = best`), e o programa avisa ao Windows que cuida da própria escala (`DPI awareness`), para o sistema não borrar a janela.
17. **Detecção da cabeça virada.** O classificador do professor (rosto de frente) perde o rosto quando a cabeça gira. Por isso o `Detector::ler()` tenta 4 métodos, nesta ordem:
   1. **Frente:** `haarcascade_frontalface`, com `scaleFactor` 1.2 (o professor usava 1.3; 1.2 testa mais tamanhos).
   2. **Perfil:** `haarcascade_profileface`. Como ele só reconhece um lado do rosto, procura também na imagem espelhada (`cv::flip`) e depois corrige o x (`x = largura − x − w`).
   3. **Rastreio:** `cv::matchTemplate` (TM_CCOEFF_NORMED) procura o pedaço da imagem do último rosto numa janela 2× maior em volta dele, por até ~1 s. Aceita se a nota passar de 0,5.
   4. **Memória:** por até ~0,3 s mantém a última posição, para o jogo não pausar por um instante.

   Na tela "Testar detecção" aparece qual método achou o rosto, e a cor do retângulo muda: verde (frente), azul (perfil), amarelo (rastreio), cinza (memória).
18. **Dificuldade recomeça depois da nave-mãe.** A velocidade dos asteroides (`95 + min(2,5 × d, 150)` px/s no reto; zigue-zague começa em 80 e resistente em 60, valores em `Config.h`) e o intervalo entre eles (`max(0,45; 1,05 − 0,012 × d)` s) dependem de `d = dificuldade()`, que é o número de pontos feitos **desde a última nave-mãe destruída** (`pontos − pontosNoUltimoOvni`). Quando ela é destruída, `d` volta a 0: os asteroides voltam na velocidade do início e aceleram de novo. Os tipos liberados (zigue-zague a partir de 5 pontos, resistente a partir de 15) continuam valendo pelo total de pontos.
19. **`main.cpp` organizado como o facedetect.** O laço de `jogar()` tem uma linha por etapa, na mesma ordem do código do professor: `lerTeclas` (waitKey) → `camera.ler` (capture >> frame) → `detector.ler` (detectAndDraw) → `jogo.atualizar` → `jogo.desenhar` → `janela.mostrar` (imshow). A janela SDL foi para a classe `Janela` e a webcam para a classe `Camera`. O autoteste ficou numa função separada.
