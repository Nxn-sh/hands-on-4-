#!/bin/bash
# Uso: ./compile.sh <archivo.cpp>      (genera ./raylib_app)
if [ -z "$1" ]; then echo "Uso: ./compile.sh <archivo.cpp>"; exit 1; fi
SRC="$1"; OUT="raylib_app"
echo "Compilando $SRC..."
if [[ "$(uname)" == "Darwin" ]]; then
  clang++ "$SRC" -o "$OUT" -std=c++17 -I/opt/homebrew/include -L/opt/homebrew/lib -lraylib \
    -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
else
  g++ "$SRC" -o "$OUT" -std=c++17 $(pkg-config --cflags --libs raylib 2>/dev/null || echo "-lraylib -lGL -lm -lpthread -ldl -lrt -lX11")
fi
[ $? -eq 0 ] && echo " ... ejecutable generado: ./$OUT" || { echo "Falló la compilación."; exit 1; }
