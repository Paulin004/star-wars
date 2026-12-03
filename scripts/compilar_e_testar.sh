#!/usr/bin/env bash
# Roda os testes da logica, compila o StarWars.exe e verifica sem webcam.
cd "$(dirname "$0")/.."
exec > >(tee "scripts/log_compilacao.txt") 2>&1
echo "== $(date '+%d/%m/%Y %H:%M:%S') | $(g++ --version | head -1)"
echo "== Testes da logica (testes/teste_logica.cpp)"
(cd testes && g++ -std=c++17 -O2 -Wall -Wextra teste_logica.cpp -o teste_logica.exe && ./teste_logica.exe); echo "codigo testes: $?"
echo "== Compilando StarWars.exe (main.cpp inclui os .h)"
g++ -std=c++17 -O2 -Wall -Wextra -IC:/msys64/ucrt64/include/opencv5 -IC:/msys64/ucrt64/include main.cpp \
  -LC:/msys64/ucrt64/lib -lopencv_xobjdetect -lopencv_videoio -lopencv_imgcodecs -lopencv_geometry -lopencv_imgproc -lopencv_core -lSDL2 \
  -o StarWars.exe
echo "codigo compilacao: $?"
echo "== Verificacao sem webcam (rodando de outra pasta, para provar que nao depende da pasta atual)"
cd /tmp && "$OLDPWD/StarWars.exe" --verificar; echo "codigo verificar: $?"
echo "== Fim"
