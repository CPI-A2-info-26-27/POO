#!/usr/bin/env bash
# Compile l'interface graphique V2 (accueil des consoles). Usage : ./build_v2.sh [run] [fichier.txt]
set -e
cd "$(dirname "$0")"

# SFML installé à la main dans ~/.local/sfml-2.6 (sinon on utilise celui du système)
SFML="$HOME/.local/sfml-2.6"
FLAGS=""
if [ -d "$SFML" ]; then
    FLAGS="-I$SFML/include -L$SFML/lib -Wl,-rpath,$SFML/lib"
fi

g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o ../gameboy_v2 $FLAGS \
    -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system
echo "Build OK : groupe1/code/gameboy_v2"

if [ "$1" = "run" ]; then
    ../gameboy_v2 "$2"
fi
