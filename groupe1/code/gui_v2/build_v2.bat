@echo off
cd /d "%~dp0"
rem il faut mingw64 dans C:\mingw64 et SFML 2.6.2 dans C:\SFML-2.6.2
set SFML=C:\SFML-2.6.2

set GPP=g++
if exist C:\mingw64\bin\g++.exe set GPP=C:\mingw64\bin\g++.exe
set PATH=C:\mingw64\bin;%PATH%

%GPP% -std=c++17 -O2 -Wall -Wextra main.cpp -o ..\gameboy_v2.exe -I"%SFML%\include" -L"%SFML%\lib" -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system
if errorlevel 1 (
    echo La compilation a echoue.
    pause
    exit /b 1
)

rem on copie les DLL a cote de l'exe sinon il ne se lance pas
copy /y "%SFML%\bin\sfml-graphics-2.dll" .. >nul
copy /y "%SFML%\bin\sfml-window-2.dll" .. >nul
copy /y "%SFML%\bin\sfml-system-2.dll" .. >nul
copy /y "%SFML%\bin\sfml-audio-2.dll" .. >nul
copy /y "%SFML%\bin\openal32.dll" .. >nul
if exist "C:\mingw64\bin\libstdc++-6.dll" (
    copy /y "C:\mingw64\bin\libstdc++-6.dll" .. >nul
    copy /y "C:\mingw64\bin\libgcc_s_seh-1.dll" .. >nul
    copy /y "C:\mingw64\bin\libwinpthread-1.dll" .. >nul
)
echo Build OK : groupe1\code\gameboy_v2.exe

if "%1"=="run" ..\gameboy_v2.exe %2
