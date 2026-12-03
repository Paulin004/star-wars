#!/usr/bin/env bash
# Monta dist/StarWars: exe + DLLs + assets. Roda em qualquer Windows 64 bits, sem MSYS2.
cd "$(dirname "$0")/.."
exec > >(tee "scripts/log_empacotamento.txt") 2>&1
D=dist/StarWars
rm -rf dist && mkdir -p "$D"
cp StarWars.exe "$D/" && cp -r assets "$D/" && cp recorde.txt "$D/" 2>/dev/null
# O SDL2 do MSYS2 e o sdl2-compat: ele carrega o SDL3.dll durante a execucao (o ldd nao mostra).
EXTRAS="/ucrt64/bin/SDL3.dll"
ldd StarWars.exe $EXTRAS | awk '$3 ~ /^\/ucrt64\// {print $3}' | sort -u | while read -r dll; do cp "$dll" "$D/"; done
cp $EXTRAS "$D/"
echo "DLLs: $(ls "$D"/*.dll | wc -l) | tamanho: $(du -sh "$D" | cut -f1)"
echo "== Teste da pasta dist sem o MSYS2 no PATH"
PATH="/c/Windows/System32:/c/Windows" "$D/StarWars.exe" --verificar; echo "codigo verificar dist: $?"
