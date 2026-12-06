#include <stdio.h>
#include <stdlib.h>
#include "rlgl.h"
#include "grafo.h"

// Reserva memoria para n vertices (calloc los deja en cero)
int grafo_crear(Grafo *g, int n)
{
    g->v = (Puntos *)calloc(n, sizeof(Puntos));
    g->n = g->v ? n : 0;
    return g->v != NULL;
}

//crear_punto, ahora recibe el grafo donde escribir 
void crear_punto(Grafo *g, int idx, const char *nombre, float x, float y, float z)
{
    Puntos *p = &g->v[idx];
    snprintf(p->nombre, sizeof(p->nombre), "%s", nombre);
    p->x = x;
    p->y = y;
    p->z = z;
    p->h = (x + 1.0f) / 2.0f;
    p->v = (y + 1.0f) / 2.0f;
    p->adyacente = NULL;
}

//conexion: inserta un nodo al inicio de la lista de 'origen' 
void conexion(Grafo *g, int origen, int destino)
{
    Vecino *nuevo = (Vecino *)malloc(sizeof(Vecino));
    if (!nuevo) return;
    nuevo->destino = destino;
    nuevo->sig = g->v[origen].adyacente;
    g->v[origen].adyacente = nuevo;
}

// cargar_vertices: lee el .txt a DatosVertice y luego llama a crear_punto
int grafo_cargar(Grafo *g, const char *ruta, int total)
{
    char enc[128];
    FILE *f = fopen(ruta, "r");
    if (!f) { printf("No se pudo abrir el archivo %s\n", ruta); return 0; }
    if (!fgets(enc, sizeof(enc), f)) { fclose(f); return 0; }   /* salta el encabezado */
    if (!grafo_crear(g, total)) { fclose(f); return 0; }

    for (int i = 0; i < total; i++) {
        DatosVertice d;
        if (fscanf(f, "%d %31s %f %f %f", &d.id, d.nombre, &d.x, &d.y, &d.z) != 5) {
            printf("Error de lectura de vertice %d\n", i);
            fclose(f);
            return 0;
        }
        crear_punto(g, i, d.nombre, d.x, d.y, d.z);
    }
    fclose(f);
    return 1;
}

//dib_grafo: recorre el arreglo de aristas y llama a conexion por cada una
void grafo_conectar_lista(Grafo *g, const int (*c)[2], int n)
{
    for (int i = 0; i < n; i++) conexion(g, c[i][0], c[i][1]);
}

// Libera cada nodo de cada lista y luego el arreglo de vertices 
void grafo_liberar(Grafo *g)
{
    for (int i = 0; i < g->n; i++) {
        Vecino *a = g->v[i].adyacente;
        while (a) { Vecino *s = a->sig; free(a); a = s; }
    }
    free(g->v);
    g->v = NULL;
    g->n = 0;
}

/* Dibuja la malla recorriendo la lista de adyacencia de cada vertice */
void grafo_dibujar_aristas(const Grafo *g)
{
    rlBegin(RL_LINES);
    rlColor4ub(0, 0, 0, 255);
    for (int i = 0; i < g->n; i++)
        for (Vecino *v = g->v[i].adyacente; v != NULL; v = v->sig) {
            rlVertex3f(g->v[i].x, g->v[i].y, g->v[i].z);
            rlVertex3f(g->v[v->destino].x, g->v[v->destino].y, g->v[v->destino].z);
        }
    rlEnd();
}