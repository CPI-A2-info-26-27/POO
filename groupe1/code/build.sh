#!/usr/bin/env bash
set -e

cd "$(dirname "$0")"

# compile le mode console (main.cpp inclut tous les autres .cpp)
g++ -std=c++17 -Wall -Wextra -o life main.cpp
echo "Build OK: ./life"

# compile aussi l'interface graphique (gui/), ca donne ./gameboy
bash gui/build_gui.sh

if [ "$1" = "run" ]; then
    ./life
fi
