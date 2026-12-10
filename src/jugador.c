#include <math.h>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "nave.h"
#include "jugador.h"

#define VELOCIDAD      6.0f     //unidades por segundo
#define ROLL_MAX      25.0f     // grados de inclinacion al moverse de lado 
#define ROLL_SUAVIDAD  8.0f     // mayor = el alabeo responde mas rapido 
#define CADENCIA       0.20f    // segundos entre disparos
#define VEL_DISPARO   14.0f     // unidades por segundo
#define RADIO_DISPARO  0.08f
#define TIEMPO_INVULNERABLE 1.0f

void jugador_iniciar(Jugador *j)
{
    j->pos  = (Vector3){ 0.0f, 0.0f, 0.0f };
    j->roll = 0.0f;
    j->enfriamiento = 0.0f;
    j->vida = VIDA_JUGADOR;
    j->invulnerable = 0.0f;
}

void jugador_actualizar(Jugador *j, float dt)
{
    /*Leer el teclado: -1, 0 o +1 en cada eje */
    float ix = (float)((IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) - (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)));
    float iy = (float)((IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    - (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)));

    /*Que ir en diagonal no sea mas rapido: el vector (ix, iy) debe medir 1 */
    float dx = ix, dy = iy;
    float largo = sqrtf(dx * dx + dy * dy);
    if (largo > 0.0f) { dx /= largo; dy /= largo; }

    /*Mover y mantener dentro del mapa */
    j->pos.x += dx * VELOCIDAD * dt;
    j->pos.y += dy * VELOCIDAD * dt;
    j->pos.x = Clamp(j->pos.x, -LIMITE_X, LIMITE_X);
    j->pos.y = Clamp(j->pos.y, LIMITE_Y_MIN, LIMITE_Y_MAX);

    /*Alabeo: el ala se inclina hacia el lado en que te mueves y vuelve a 0 al soltar */
    float objetivo = ix * ROLL_MAX;
    j->roll = Lerp(j->roll, objetivo, 1.0f - expf(-ROLL_SUAVIDAD * dt));

    /*La proteccion tras un golpe se va agotando */
    if (j->invulnerable > 0.0f) j->invulnerable -= dt;
}

void jugador_disparar(Jugador *j, ListaProy *disparos, float dt)
{
    j->enfriamiento -= dt;
    if (IsKeyDown(KEY_SPACE) && j->enfriamiento <= 0.0f) {
        Vector3 punta = { j->pos.x, j->pos.y + 0.7f, j->pos.z };   //punta de la nave 
        proy_disparar(disparos, punta, (Vector3){ 0.0f, VEL_DISPARO, 0.0f }, RADIO_DISPARO);
        j->enfriamiento = CADENCIA;
    }
}

/* Resta vida siempre y cuando no este protegida y devuelve 1 si el golpe conto */
int jugador_recibir_dano(Jugador *j, int dano)
{
    if (j->invulnerable > 0.0f) return 0;
    j->vida -= dano;
    if (j->vida < 0) j->vida = 0;
    j->invulnerable = TIEMPO_INVULNERABLE;
    return 1;
}

void jugador_dibujar(const Jugador *j, int malla)
{
    /* Mientras esta protegida, parpadea: se salta el dibujo en intervalos de 0.1 s */
    if (j->invulnerable > 0.0f && ((int)(j->invulnerable * 10.0f) % 2 == 0)) return;

    rlPushMatrix();
        rlTranslatef(j->pos.x, j->pos.y, j->pos.z);
        rlRotatef(j->roll, 0, 1, 0);       //alabeo sobre su eje longitudinal (la punta apunta a +Y)
        rlScalef(NAVE_ESCALA, NAVE_ESCALA, NAVE_ESCALA);
        nave_dibujar(malla);
    rlPopMatrix();
}