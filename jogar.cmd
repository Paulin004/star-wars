@echo off
rem Abre o jogo usando as DLLs do MSYS2 (para outro PC use dist\StarWars\StarWars.exe).
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
"%~dp0StarWars.exe"
if errorlevel 1 pause
