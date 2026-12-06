#ifndef GRAFO_H
#define GRAFO_H

// Nodo de lista enlazada: una conexion hacia otro vertice
typedef struct Vecino {
    int destino;
    struct Vecino *sig;
} Vecino;

// Vertice del grafo en tiempo de ejecucion
typedef struct {
    char nombre[32];
    float x, y, z;
    float h, v;          /* coordenadas de textura */
    Vecino *adyacente;   /* primer vecino de la lista */
} Puntos;

//vertice
typedef struct {
    int id;
    char nombre[32];
    float x, y, z;
} DatosVertice;

/* Un grafo = n vertices. Ahora hay uno por malla (nave, rostro) */
typedef struct {
    int n;
    Puntos *v;
} Grafo;

int  grafo_crear(Grafo *g, int n);
void crear_punto(Grafo *g, int idx, const char *nombre, float x, float y, float z);
void conexion(Grafo *g, int origen, int destino);
int  grafo_cargar(Grafo *g, const char *ruta, int total);
void grafo_conectar_lista(Grafo *g, const int (*c)[2], int n);
void grafo_liberar(Grafo *g);
void grafo_dibujar_aristas(const Grafo *g);

#endif