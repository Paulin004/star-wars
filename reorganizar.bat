@echo off
cd /d "%~dp0"
set MSYSTEM=UCRT64
set CHERE_INVOKING=1
C:\msys64\usr\bin\bash.exe -l "./reorganizar.sh"
del "%~dp0reorganizar.sh"
echo.
echo Concluido. Pode fechar esta janela.
pause
(goto) 2>nul & del "%~f0"
