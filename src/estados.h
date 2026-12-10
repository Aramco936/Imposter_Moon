#ifndef ESTADOS_H
#define ESTADOS_H

/* Estados del juego. Se guardan en una PILA: Menu -> Cinematica -> Juego -> Pausa */
typedef enum {
    ST_MENU,
    ST_CINEMATICA,
    ST_JUEGO,
    ST_PAUSA,
    ST_VICTORIA,
    ST_DERROTA
} Estado;

void   estado_push(Estado e);   // entra a un estado (queda encima) 
Estado estado_pop();            // sale del estado actual y lo devuelve 
Estado estado_tope();           // el estado actual 
Estado estado_bajo_tope();      // el que quedo debajo (ej. el juego, cuando estas en pausa)
void   estado_vaciar();

#endif