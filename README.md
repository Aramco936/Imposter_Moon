# Imposter Moon
Videojuego 3D en C con raylib + OpenGL (rlgl) para el Proyecto Final de Graficacion por Computadora.

## Compilar (Windows, raylib instalado en C:/raylib)
gcc src/*.c -o build/imposter_moon.exe -I C:/raylib/raylib/src -L C:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm

## Ejecutar (desde la raiz del proyecto)
./build/imposter_moon.exe