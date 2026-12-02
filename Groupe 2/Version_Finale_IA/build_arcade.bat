@echo off
rem Compile le jeu de la vie version ARCADE et prepare le dossier arcade\ (exe + DLL + grilles)
rem Prerequis : MSYS2 UCRT64 (g++) dans C:\msys64 et SFML 2.6.2 dans C:\SFML-2.6.2
setlocal
cd /d "%~dp0"
set GPP=C:\msys64\ucrt64\bin
set SFML=C:\SFML-2.6.2
set PATH=%GPP%;%PATH%

if not exist arcade mkdir arcade
if not exist arcade\grilles mkdir arcade\grilles

windres arcade.rc -O coff -o arcade_res.o || goto :error
g++ -std=c++17 -O2 -Wall arcade_main.cpp arcade_res.o -o arcade\JeuDeLaVie_Arcade.exe ^
    -I"%SFML%\include" -L"%SFML%\lib" -lsfml-graphics -lsfml-window -lsfml-system -lwinmm -mwindows || goto :error
del arcade_res.o

copy /y "%SFML%\bin\sfml-graphics-2.dll" arcade\ >nul
copy /y "%SFML%\bin\sfml-window-2.dll" arcade\ >nul
copy /y "%SFML%\bin\sfml-system-2.dll" arcade\ >nul
copy /y "%GPP%\libstdc++-6.dll" arcade\ >nul
copy /y "%GPP%\libgcc_s_seh-1.dll" arcade\ >nul
copy /y "%GPP%\libwinpthread-1.dll" arcade\ >nul
copy /y Exemple*.txt arcade\grilles\ >nul
copy /y exemple.txt arcade\grilles\ >nul

echo.
echo OK : arcade\JeuDeLaVie_Arcade.exe
exit /b 0

:error
echo ECHEC DE LA COMPILATION
exit /b 1
