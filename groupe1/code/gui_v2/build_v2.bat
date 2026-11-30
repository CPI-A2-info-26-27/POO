@echo off
rem Compile l'interface graphique V2 (accueil des consoles) sous Windows.
rem Il faut : le compilateur WinLibs dans C:\mingw64 (dans le PATH)
rem           et SFML 2.6.2 (GCC 13.1.0 MinGW SEH 64-bit) dans C:\SFML-2.6.2
cd /d "%~dp0"
set SFML=C:\SFML-2.6.2

rem On prend le compilateur de C:\mingw64 s'il existe (celui qui va avec SFML 2.6.2)
set GPP=g++
if exist C:\mingw64\bin\g++.exe set GPP=C:\mingw64\bin\g++.exe
set PATH=C:\mingw64\bin;%PATH%

%GPP% -std=c++17 -O2 -Wall -Wextra main.cpp -o ..\gameboy_v2.exe -I"%SFML%\include" -L"%SFML%\lib" -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system
if errorlevel 1 (
    echo La compilation a echoue.
    pause
    exit /b 1
)

rem Le programme a besoin des DLL de SFML a cote de lui
copy /y "%SFML%\bin\sfml-graphics-2.dll" .. >nul
copy /y "%SFML%\bin\sfml-window-2.dll" .. >nul
copy /y "%SFML%\bin\sfml-system-2.dll" .. >nul
rem V2 : les sons (sfml-audio a besoin d'OpenAL)
copy /y "%SFML%\bin\sfml-audio-2.dll" .. >nul
copy /y "%SFML%\bin\openal32.dll" .. >nul
rem ... et des DLL du compilateur qui vont avec (sinon Windows peut prendre
rem celles d'un autre g++ installe sur le PC : erreur "point d'entree introuvable")
if exist "C:\mingw64\bin\libstdc++-6.dll" (
    copy /y "C:\mingw64\bin\libstdc++-6.dll" .. >nul
    copy /y "C:\mingw64\bin\libgcc_s_seh-1.dll" .. >nul
    copy /y "C:\mingw64\bin\libwinpthread-1.dll" .. >nul
)
echo Build OK : groupe1\code\gameboy_v2.exe

if "%1"=="run" ..\gameboy_v2.exe %2
