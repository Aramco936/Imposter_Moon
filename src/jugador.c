#include <math.h>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "nave.h"
#include "jugador.h"
#include "audio.h"

#define VELOCIDAD           6.0f    // unidades por segundo
#define ROLL_MAX           25.0f    // grados de inclinacion al moverse de lado
#define ROLL_SUAVIDAD       8.0f    // mayor = el alabeo responde mas rapido
#define CADENCIA            0.20f   // segundos entre disparos normales
#define VEL_DISPARO        14.0f    // unidades por segundo
#define RADIO_DISPARO       0.08f
#define VEL_POTENTE        18.0f
#define RADIO_POTENTE       0.20f
#define TIEMPO_INVULNERABLE 1.0f

/* Restablece posicion, rotaciones, vida y energia al iniciar partida */
void jugador_iniciar(Jugador *j)
{
    j->pos          = (Vector3){ 0.0f, 0.0f, 0.0f };
    j->roll         = 0.0f;
    j->pitch        = 0.0f;
    j->enfriamiento = 0.0f;
    j->vida         = VIDA_JUGADOR;
    j->energia      = 0;
    j->invulnerable = 0.0f;
}

/* Actualiza el movimiento en 4 direcciones o la animacion de caida si murio */
void jugador_actualizar(Jugador *j, float dt)
{
    /* Si la vida llego a 0, la nave pierde el control y se desploma */
    if (j->vida <= 0) {
        j->pos.z -= 2.4f * dt;
        j->roll  += 380.0f * dt;
        j->pitch -= 55.0f * dt;
        return;
    }

    /* Lectura de movimiento y normalizacion para no ir mas rapido en diagonal */
    float ix = (float)((IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) - (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)));
    float iy = (float)((IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    - (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)));

    float dx = ix, dy = iy;
    float largo = sqrtf(dx * dx + dy * dy);
    if (largo > 0.0f) { dx /= largo; dy /= largo; }

    j->pos.x += dx * VELOCIDAD * dt;
    j->pos.y += dy * VELOCIDAD * dt;
    j->pos.x = Clamp(j->pos.x, -LIMITE_X, LIMITE_X);
    j->pos.y = Clamp(j->pos.y, LIMITE_Y_MIN, LIMITE_Y_MAX);

    /* Alabeo suave segun el desplazamiento lateral */
    float objetivo = ix * ROLL_MAX;
    j->roll = Lerp(j->roll, objetivo, 1.0f - expf(-ROLL_SUAVIDAD * dt));

    if (j->invulnerable > 0.0f) j->invulnerable -= dt;
}

/* Disparo basico continuo con ESPACIO respetando la cadencia */
void jugador_disparar(Jugador *j, ListaProy *disparos, float dt)
{
    if (j->vida <= 0) return;
    j->enfriamiento -= dt;
    if (IsKeyDown(KEY_SPACE) && j->enfriamiento <= 0.0f) {
        Vector3 punta = { j->pos.x, j->pos.y + 0.7f, j->pos.z };
        proy_disparar(disparos, punta, (Vector3){ 0.0f, VEL_DISPARO, 0.0f }, RADIO_DISPARO);
        audio_laser();
        j->enfriamiento = CADENCIA;
    }
}

/* Acumula energia al atravesar aros de luz sin pasar del maximo */
void jugador_recargar_energia(Jugador *j, int cantidad)
{
    if (j->vida <= 0) return;
    j->energia += cantidad;
    if (j->energia > ENERGIA_MAX) j->energia = ENERGIA_MAX;
}

/* Consume la barra llena para lanzar el ataque potente con E o SHIFT */
int jugador_disparar_potente(Jugador *j, ListaProy *potentes)
{
    if (j->vida <= 0 || j->energia < ENERGIA_MAX) return 0;
    if (!IsKeyPressed(KEY_E) && !IsKeyPressed(KEY_LEFT_SHIFT)) return 0;

    /* Rafaga triple de energia cargada */
    proy_disparar(potentes,(Vector3){ j->pos.x, j->pos.y + 0.8f, j->pos.z },(Vector3){ 0.0f, VEL_POTENTE, 0.0f }, RADIO_POTENTE);
    proy_disparar(potentes,(Vector3){ j->pos.x - 0.35f, j->pos.y + 0.6f, j->pos.z },(Vector3){ -2.2f, VEL_POTENTE, 0.0f }, RADIO_POTENTE);
    proy_disparar(potentes,(Vector3){ j->pos.x + 0.35f, j->pos.y + 0.6f, j->pos.z },(Vector3){  2.2f, VEL_POTENTE, 0.0f }, RADIO_POTENTE);

    j->energia = 0;
    audio_potente();
    return 1;
}

/* Descuenta vida y activa proteccion breve para evitar multiples golpes seguidos */
int jugador_recibir_dano(Jugador *j, int dano)
{
    if (j->vida <= 0 || j->invulnerable > 0.0f) return 0;
    j->vida -= dano;
    if (j->vida < 0) j->vida = 0;
    j->invulnerable = TIEMPO_INVULNERABLE;
    audio_dano();
    return 1;
}

/* Dibuja la nave con parpadeo si es invulnerable tras un impacto */
void jugador_dibujar(const Jugador *j, int malla)
{
    if (j->vida > 0 && j->invulnerable > 0.0f && ((int)(j->invulnerable * 10.0f) % 2 == 0)) return;

    rlPushMatrix();
        rlTranslatef(j->pos.x, j->pos.y, j->pos.z);
        rlRotatef(j->pitch, 1, 0, 0);
        rlRotatef(j->roll,  0, 1, 0);
        rlScalef(NAVE_ESCALA, NAVE_ESCALA, NAVE_ESCALA);
        nave_dibujar(malla);
    rlPopMatrix();
}