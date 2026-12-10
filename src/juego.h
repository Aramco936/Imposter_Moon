#ifndef JUEGO_H
#define JUEGO_H

/* El combate: la nave del jugador contra la luna impostora */
void juego_reiniciar();                 /* deja todo como al empezar */
void juego_actualizar(float dt);            /* un paso de la logica (solo en estado JUEGO) */
int  juego_resultado();                 /* 0 sigue, 1 victoria */
void juego_alternar_malla();
void juego_dibujar(int con_hud);            /* el mundo 3D y, si se pide, el HUD */

#endif