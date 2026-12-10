#include "estados.h"

#define MAX_ESTADOS 16

static Estado pila[MAX_ESTADOS];
static int    n = 0;                /* cuantos estados hay en la pila */

void estado_push(Estado e)
{
    if (n < MAX_ESTADOS) pila[n++] = e;
}

Estado estado_pop()
{
    return (n > 0) ? pila[--n] : ST_MENU;
}

Estado estado_tope()
{
    return (n > 0) ? pila[n - 1] : ST_MENU;
}

Estado estado_bajo_tope()
{
    return (n > 1) ? pila[n - 2] : ST_MENU;
}

void estado_vaciar() { n = 0; }