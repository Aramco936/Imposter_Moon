#include <stdlib.h>
#include "raylib.h"
#include "proyectiles.h"

#define PROY_Y_MAX   16.0f      // mas alla de esto y el proyectil se elimina 
#define PROY_LARGO    0.6f      // largo del rayo que se dibuja 

void proy_disparar(ListaProy *l, Vector3 pos, Vector3 vel)
{
    Proyectil *p = (Proyectil *)malloc(sizeof(Proyectil));
    if (!p) return;
    p->pos = pos;
    p->vel = vel;
    p->sig = l->cabeza;          // el nuevo apunta al que era el primero
    l->cabeza = p;               //y pasa a ser el primero 
    l->n++;
}

void proy_actualizar(ListaProy *l, float dt)
{
    Proyectil **pp = &l->cabeza;             // pp apunta al "enlace" que apunta a p 
    while (*pp) {
        Proyectil *p = *pp;
        p->pos.x += p->vel.x * dt;
        p->pos.y += p->vel.y * dt;
        p->pos.z += p->vel.z * dt;
        if (p->pos.y > PROY_Y_MAX) {         // salio del escenario: se quita de la lista
            *pp = p->sig;
            free(p);
            l->n--;
        } else {
            pp = &p->sig;
        }
    }
}

// Quita los proyectiles que tocan el circulo (en el plano XY) y devuelve cuantos fueron
int proy_colision_circulo(ListaProy *l, float cx, float cy, float radio)
{
    int golpes = 0;
    Proyectil **pp = &l->cabeza;
    while (*pp) {
        Proyectil *p = *pp;
        float dx = p->pos.x - cx, dy = p->pos.y - cy;
        if (dx * dx + dy * dy < radio * radio) {
            *pp = p->sig;
            free(p);
            l->n--;
            golpes++;
        } else {
            pp = &p->sig;
        }
    }
    return golpes;
}

void proy_dibujar(const ListaProy *l)
{
    for (const Proyectil *p = l->cabeza; p; p = p->sig) {
        Vector3 fin = { p->pos.x, p->pos.y + PROY_LARGO, p->pos.z };
        DrawCylinderEx(p->pos, fin, 0.06f, 0.06f, 8, SKYBLUE);
    }
}

void proy_vaciar(ListaProy *l)
{
    while (l->cabeza) {
        Proyectil *s = l->cabeza->sig;
        free(l->cabeza);
        l->cabeza = s;
    }
    l->n = 0;
}