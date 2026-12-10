#ifndef PROYECTILES_H
#define PROYECTILES_H
#include "raylib.h"

// Lista enlazada de proyectiles: se agrega al inicio (rapido) y se quita desde cualquier posicion 
typedef struct Proyectil {
    Vector3 pos;
    Vector3 vel;                 // unidades por segundo
    float   r;                   // radio del proyectil (para colisionar y para dibujarlo)
    struct Proyectil *sig;
} Proyectil;

typedef struct {
    Proyectil *cabeza;           // primer proyectil (NULL si no hay ninguno) 
    int n;                       // cuantos hay activos 
} ListaProy;

void proy_disparar(ListaProy *l, Vector3 pos, Vector3 vel, float r);
void proy_actualizar(ListaProy *l, float dt);
int  proy_colision_circulo(ListaProy *l, float cx, float cy, float radio);
void proy_dibujar(const ListaProy *l, Color color);
void proy_vaciar(ListaProy *l);
#endif