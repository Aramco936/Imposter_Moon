#include <stdbool.h>
#include "raylib.h"
#include "nave.h"
#include "rostro.h"
#include "heroe.h"
#include "iluminacion.h"
#include "estados.h"
#include "juego.h"
#include "cinematica.h"
#include "audio.h"

#define N_OPCIONES 3

static void texto_centrado(const char *t, int y, int tam, Color c)
{
    DrawText(t, (GetScreenWidth() - MeasureText(t, tam)) / 2, y, tam, c);
}

static void ir_al_menu(void)
{
    cinematica_liberar();
    estado_vaciar();
    estado_push(ST_MENU);
}

int main(void)
{
    InitWindow(900, 900, "Imposter Moon");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);                  /* ESC ya no cierra la ventana: la usamos en los menus */

    BeginDrawing();
        ClearBackground(BLACK);
        DrawText("Cargando...", 20, 20, 20, RAYWHITE);
    EndDrawing();
    
    audio_iniciar();

    if (!nave_cargar("assets/vertices_nave.txt")) return 1;
    if (!rostro_cargar("assets/verticesz.txt", "assets/texturavillano.png")) return 1;
    if (!heroe_cargar("assets/heroe.txt", "assets/texturaheroe.png")) return 1;
    if (!iluminacion_cargar()) return 1;

    const char *opciones[N_OPCIONES] = { "Iniciar cinematica e historia", "Jugar partida directa", "Salir" };
    int  opcion = 0;
    bool salir = false;

    juego_reiniciar();
    estado_push(ST_MENU);

    while (!salir && !WindowShouldClose())
    {
        float dt = GetFrameTime();
        if (dt > 0.1f) dt = 0.1f;
        Estado e = estado_tope();

        if (IsKeyPressed(KEY_M)) {
            juego_alternar_malla();
            cinematica_alternar_malla();
        }

        //entrada y logica segun el estado
        switch (e) {
        case ST_MENU:
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) opcion = (opcion + 1) % N_OPCIONES;
            if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W)) opcion = (opcion + N_OPCIONES - 1) % N_OPCIONES;
            if (IsKeyPressed(KEY_ENTER)) {
                if (opcion == 0)      { cinematica_iniciar(); estado_push(ST_CINEMATICA); }
                else if (opcion == 1) { juego_reiniciar();    estado_push(ST_JUEGO); }
                else                  salir = true;
            }
            break;

        case ST_CINEMATICA:
            if (IsKeyPressed(KEY_P)) {
                estado_push(ST_PAUSA);
            } else {
                cinematica_actualizar(dt);
                if (cinematica_terminada() || IsKeyPressed(KEY_ENTER)) {
                    cinematica_liberar();
                    estado_pop();              //sale de la cinematica
                    juego_reiniciar();
                    estado_push(ST_JUEGO);     //y entra al juego
                } else if (IsKeyPressed(KEY_ESCAPE)) {
                    ir_al_menu();
                }
            }
            break;

        case ST_JUEGO:
            if (IsKeyPressed(KEY_P)) estado_push(ST_PAUSA);
            else if (IsKeyPressed(KEY_ESCAPE)) ir_al_menu();
            else {
                juego_actualizar(dt);
                int r = juego_resultado();
                if (r == 1)  estado_push(ST_VICTORIA);
                if (r == -1) estado_push(ST_DERROTA);
            }
            break;

        case ST_PAUSA:
            if (IsKeyPressed(KEY_P)) {
                estado_pop();                        /* continuar */
            } else if (IsKeyPressed(KEY_R)) {
                Estado anterior = estado_bajo_tope();
                estado_pop();
                if (anterior == ST_CINEMATICA) cinematica_iniciar();
                else                           juego_reiniciar();
            } else if (IsKeyPressed(KEY_ESCAPE)) {
                ir_al_menu();
            }
            break;

        case ST_VICTORIA:
        case ST_DERROTA:
            if (IsKeyPressed(KEY_R)) { estado_pop(); juego_reiniciar(); }
            else if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)) ir_al_menu();
            break;
        }

        if (estado_tope() != ST_PAUSA) rostro_actualizar(dt);     //la cara no se anima en pausa 

        //dibujo
        e = estado_tope();                             // pudo cambiar arriba 
        Estado base = (e == ST_PAUSA || e == ST_VICTORIA || e == ST_DERROTA) ? estado_bajo_tope() : e;

        BeginDrawing();
            ClearBackground((Color){ 5, 5, 15, 255 });

            if (base == ST_CINEMATICA) cinematica_dibujar();
            else if (base == ST_JUEGO) juego_dibujar(true);
            else                       juego_dibujar(false);   // menu usa el mundo de fondo

            int w = GetScreenWidth(), h = GetScreenHeight();
            if (e == ST_MENU) {
                DrawRectangle(0, 0, w, h, Fade(BLACK, 0.55f));
                texto_centrado("IMPOSTER MOON", 150, 60, RAYWHITE);
                for (int i = 0; i < N_OPCIONES; i++) {
                    Color c = (i == opcion) ? YELLOW : RAYWHITE;
                    const char *t = TextFormat(i == opcion ? "> %s <" : "%s", opciones[i]);
                    texto_centrado(t, 400 + i * 50, 30, c);
                }
                texto_centrado("W/S o flechas: elegir | ENTER: aceptar", 800, 20, GRAY);
            } else if (e == ST_PAUSA) {
                DrawRectangle(0, 0, w, h, Fade(BLACK, 0.55f));
                texto_centrado("PAUSA", 380, 60, RAYWHITE);
                texto_centrado("P: continuar | R: reiniciar | ESC: menu", 460, 24, GRAY);
            } else if (e == ST_VICTORIA) {
                DrawRectangle(0, 0, w, h, Fade(BLACK, 0.55f));
                texto_centrado("VICTORIA", 380, 60, YELLOW);
                texto_centrado("La luna impostora cayo", 450, 28, RAYWHITE);
                texto_centrado("R: jugar de nuevo | ESC: menu", 500, 24, GRAY);
            } else if (e == ST_DERROTA) {
                DrawRectangle(0, 0, w, h, Fade(BLACK, 0.55f));
                texto_centrado("DERROTA", 380, 60, RED);
                texto_centrado("R: reintentar | ESC: menu", 460, 24, GRAY);
            }
        EndDrawing();
    }

    cinematica_liberar();
    heroe_liberar();
    iluminacion_liberar();
    audio_liberar();
    CloseWindow();
    return 0;
}