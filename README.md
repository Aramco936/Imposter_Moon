# Imposter Moon
Videojuego 3D en tercera persona desarrollado en lenguaje **C** con **Raylib**, **rlgl** y shaders personalizados en **GLSL 330**.

En *Imposter Moon* interpretas a **Mike Montes**, piloto espacial del planeta *Sandwhite C-67*, quien debe despegar en su caza experimental para enfrentar a una entidad alienígena con rostro propio que ha usurpado la órbita de la Luna real.

## Compilar (Windows, raylib instalado en C:/raylib)
gcc src/*.c -o build/imposter_moon.exe -I C:/raylib/raylib/src -L C:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm

## Ejecutar (desde la raiz del proyecto)
./build/imposter_moon.exe

---

## Estructura del Repositorio

```text
ImposterMoon/
├── src/            # Código fuente (.c y .h)
├── assets/         # Vértices, texturas y shaders (luz.vs, luz.fs)
├── doc/            # Documentación final en PDF y diagramas de arquitectura
├── build/          # Scripts y archivos de compilación
└── README.md       # Instrucciones del proyecto
```

---

## Dependencias

* **Compilador:** GCC (MinGW-w64 / MSYS2 en Windows, o GCC estándar en Linux).
* **Librería gráfica:** [Raylib](https://www.raylib.com/) (incluye `raylib.h`, `raymath.h` y `rlgl.h`).
* **Sistema de ventanas y audio (Windows):** `opengl32`, `gdi32`, `winmm` (enlazados durante la compilación).

---

## Clonación y Compilación

### 1. Clonar el repositorio
```bash
git clone <URL-DEL-REPOSITORIO>
cd ImposterMoon
```

### 2. Compilar (Windows - MSYS2 / MinGW64)
Desde la raíz del proyecto, ejecuta:
```bash
gcc src/*.c -o build/imposter_moon.exe -I C:/raylib/raylib/src -L C:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
```

### 3. Ejecutar
```bash
./ImposterMoon.exe
```
*(Asegúrate de ejecutarlo desde la raíz del proyecto para que encuentre correctamente la carpeta `assets/`).*

---

## Controles

| Tecla / Control | Contexto | Acción |
| :--- | :--- | :--- |
| `W` / `S` o `↑` / `↓` | Menú Principal | Navegar entre las opciones |
| `ENTER` | Menú / Cinemática | Confirmar opción o saltar directo al combate |
| `ESPACIO` / `→` | Cinemática | Avanzar a la siguiente toma |
| `W` `A` `S` `D` o Flechas | Combate | Mover la nave en las cuatro direcciones |
| `ESPACIO` | Combate | Disparo láser continuo |
| `E` o `SHIFT` izquierdo | Combate | Lanzar ataque potente triple (requiere 100% de energía) |
| `P` | Cinemática / Combate | Pausar o reanudar |
| `R` | Pausa / Fin de partida | Reiniciar cinemática o partida |
| `M` | Global | Mostrar u ocultar la malla alámbrica (aristas del grafo) |
| `1`, `2`, `3`, `4` | Nivel 2 (Jefe) | Probar expresiones faciales de la Luna (Neutro, Feliz, Enojado, Triste) |
| `ESC` | Cinemática / Juego / Pausa | Regresar al menú principal |