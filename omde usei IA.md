# Uso de Inteligência Artificial no projeto Star Wars

A IA (Claude, da Anthropic) foi usada como assistente em duas frentes principais.

## 1. Geração de imagens

- **`assets/terra.png`**: a Terra vista do espaço (oceano, continentes, nuvens e atmosfera), com fundo transparente. A IA escreveu um programa em Python/OpenCV que gera a imagem: ruído para os continentes, sombreamento, e o brilho da atmosfera feito no canal alfa.
- **`assets/ovni.png`**: a nave-mãe alienígena (disco metálico, cúpula de vidro e anel verde), também gerada por programa, com fundo transparente.
- **Efeitos desenhados no código com OpenCV**: explosão no impacto com a Terra, fogo da nave-mãe danificada (camada desfocada com `GaussianBlur` e somada à tela), a Terra explodindo e os ícones dos itens.
- Sons novos (`alerta`, `combo`, `disparo`, `terra`, `powerup`) também foram gerados por programa.

## 2. Otimização e organização do código

- Organização em classes, uma por arquivo `.h` (`classes/`), e comentários num padrão único em todo o código.
- Colisão por pixel usando o canal alfa dos PNGs, testando só a área em que as imagens se sobrepõem.
- Movimento baseado no tempo (`dt`), para o jogo ter a mesma velocidade em qualquer computador.
- Detecção da cabeça mais robusta: rosto de frente, de perfil (imagem espelhada) e rastreio com `matchTemplate`, a partir do código-base do professor (`facedetect_simple.cpp`).
- Testes automáticos da lógica e o modo `--verificar` (autoteste do jogo), além do UML.

As ideias do jogo (regras, nave-mãe, Terra, itens, top 3) e as decisões de como cada parte devia funcionar foram minhas; a IA ajudou a implementar, testar e documentar.
