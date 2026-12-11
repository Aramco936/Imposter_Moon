#ifndef JUGADOR_H
#define JUGADOR_H
#include "raylib.h"
#include "proyectiles.h"

#define NAVE_ESCALA     0.8f
#define LIMITE_X        2.8f    // la nave se mueve en x entre -LIMITE_X y +LIMITE_X
#define LIMITE_Y_MIN   -1.0f    // limite hacia atras
#define LIMITE_Y_MAX    6.0f    // limite hacia adelante
#define VIDA_JUGADOR    100
#define ENERGIA_MAX     100
#define ENERGIA_POR_ARO 35      // 3 aros cargan el 100%

/* Estado y parametros de la nave del jugador */
typedef struct {
    Vector3 pos;            // posicion en el mundo
    float   roll;           // alabeo actual en grados
    float   pitch;          // inclinacion al desplomarse
    float   enfriamiento;   // segundos para el siguiente disparo
    int     vida;           // puntos de vida
    int     energia;        // carga para el ataque potente (0 a ENERGIA_MAX)
    float   invulnerable;   // segundos de proteccion tras recibir golpe
} Jugador;

/* Ciclo de vida, acciones y renderizado de la nave */
void jugador_iniciar(Jugador *j);
void jugador_actualizar(Jugador *j, float dt);
void jugador_disparar(Jugador *j, ListaProy *disparos, float dt);
void jugador_recargar_energia(Jugador *j, int cantidad);
int  jugador_disparar_potente(Jugador *j, ListaProy *potentes);
int  jugador_recibir_dano(Jugador *j, int dano);
void jugador_dibujar(const Jugador *j, int malla);

#endif