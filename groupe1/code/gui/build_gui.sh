#!/usr/bin/env bash
# Compile l'interface graphique. Usage : ./build_gui.sh [run] [fichier.txt]
set -e
cd "$(dirname "$0")"

# SFML installé à la main dans ~/.local/sfml-2.6 (sinon on utilise celui du système)
SFML="$HOME/.local/sfml-2.6"
FLAGS=""
if [ -d "$SFML" ]; then
    FLAGS="-I$SFML/include -L$SFML/lib -Wl,-rpath,$SFML/lib"
fi

g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o ../gameboy $FLAGS \
    -lsfml-graphics -lsfml-window -lsfml-system
echo "Build OK : groupe1/code/gameboy"

if [ "$1" = "run" ]; then
    ../gameboy "$2"
fi
