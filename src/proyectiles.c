#include <stdlib.h>
#include "raylib.h"
#include "raymath.h"
#include "proyectiles.h"

/* Si un proyectil sale de esta caja, se elimina */
#define PROY_Y_MAX   16.0f      // mas alla de esto el proyectil desaparece
#define PROY_Y_MIN   -4.0f
#define PROY_X_MAX    9.0f
#define PROY_LARGO    0.6f      //largo del rayo que se dibuja

void proy_disparar(ListaProy *l, Vector3 pos, Vector3 vel, float r)
{
    Proyectil *p = (Proyectil *)malloc(sizeof(Proyectil));
    if (!p) return;
    p->pos = pos;
    p->vel = vel;
    p->r   = r;
    p->sig = l->cabeza;          // el nuevo apunta al que era el primero
    l->cabeza = p;               //y pasa a ser el primero 
    l->n++;
}

void proy_actualizar(ListaProy *l, float dt)
{
    Proyectil **pp = &l->cabeza;             //pp apunta al "enlace" que apunta a p
    while (*pp) {
        Proyectil *p = *pp;
        p->pos.x += p->vel.x * dt;
        p->pos.y += p->vel.y * dt;
        p->pos.z += p->vel.z * dt;
        if (p->pos.y > PROY_Y_MAX || p->pos.y < PROY_Y_MIN || p->pos.x > PROY_X_MAX || p->pos.x < -PROY_X_MAX) {
            *pp = p->sig;                    //salio del escenario: se quita de la lista
            free(p);
            l->n--;
        } else {
            pp = &p->sig;
        }
    }
}

/* Quita los proyectiles que tocan el circulo (en el plano XY) y devuelve cuantos fueron,
   El contacto cuenta el tamano de ambos: el radio del circulo mas el radio del proyectil. */
int proy_colision_circulo(ListaProy *l, float cx, float cy, float radio)
{
    int golpes = 0;
    Proyectil **pp = &l->cabeza;
    while (*pp) {
        Proyectil *p = *pp;
        float dx = p->pos.x - cx, dy = p->pos.y - cy;
        float suma = radio + p->r;
        if (dx * dx + dy * dy < suma * suma) {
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

void proy_dibujar(const ListaProy *l, Color color)
{
    for (const Proyectil *p = l->cabeza; p; p = p->sig) {
        /* el rayo se dibuja a lo largo de la direccion en que viaja */
        Vector3 dir = Vector3Normalize(p->vel);
        Vector3 fin = Vector3Add(p->pos, Vector3Scale(dir, PROY_LARGO));
        DrawCylinderEx(p->pos, fin, p->r, p->r, 8, color);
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