#ifndef JUGADOR_H
#define JUGADOR_H
#include "raylib.h"
#include "proyectiles.h"

#define NAVE_ESCALA   0.8f
#define LIMITE_X      2.8f      // la nave se mueve en x entre -LIMITE_X y +LIMITE_X
#define LIMITE_Y_MIN -1.0f      // limite hacia atras 
#define LIMITE_Y_MAX  6.0f      // limite hacia adelante (hacia la luna)
#define VIDA_JUGADOR  100

typedef struct {
    Vector3 pos;            // posicion en el mundo
    float   roll;           //alabeo actual en grados, giro sobre el eje de la punta
    float   enfriamiento;   // segundos que faltan para poder disparar otra vez 
    int     vida;           // puntos de vida 
    float   invulnerable;   // segundos que faltan de proteccion tras recibir un golpe
} Jugador;

void jugador_iniciar(Jugador *j);
void jugador_actualizar(Jugador *j, float dt);
void jugador_disparar(Jugador *j, ListaProy *disparos, float dt);
int  jugador_recibir_dano(Jugador *j, int dano);     // devuelve 1 si el golpe conto 
void jugador_dibujar(const Jugador *j, int malla);

#endif