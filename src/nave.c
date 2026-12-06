#include <math.h>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "grafo.h"
#include "nave.h"
#include <stdio.h>

static Grafo g;                                       // grafo de la nave
static const Vector3 LUZ = { 0.25f, 0.50f, 0.83f };  //luz temp

// Atajo: el vertice i del grafo como Vector3 de raylib 
static Vector3 P(int i) { return (Vector3){ g.v[i].x, g.v[i].y, g.v[i].z }; }

int nave_cargar(const char *ruta)
{
    if (!grafo_cargar(&g, ruta, NAVE_TOTAL)) return 0;
    grafo_conectar_lista(&g, nave_conexiones, nave_conexiones_n);
    return 1;
}

static void dibujar_grupo(const int (*t)[3], int n, Color c)
{
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < n; i++) {
        Vector3 a = P(t[i][0]), b = P(t[i][1]), d = P(t[i][2]);
        Vector3 nrm = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(d, a)));
        float k = 0.35f + 0.65f * fabsf(Vector3DotProduct(nrm, LUZ));

        rlColor4ub((unsigned char)(c.r * k), (unsigned char)(c.g * k), (unsigned char)(c.b * k), 255);
        rlVertex3f(a.x, a.y, a.z);
        rlVertex3f(b.x, b.y, b.z);
        rlVertex3f(d.x, d.y, d.z);
    }
    rlEnd();
}

//dibuja RECORRIENDO LA LISTA DE ADYACENCIA de cada vertice
static void dibujar_aristas(void)
{
    rlBegin(RL_LINES);
    rlColor4ub(0, 0, 0, 255);
    for (int i = 0; i < g.n; i++)
        for (Vecino *v = g.v[i].adyacente; v != NULL; v = v->sig) {
            rlVertex3f(g.v[i].x, g.v[i].y, g.v[i].z);
            rlVertex3f(g.v[v->destino].x, g.v[v->destino].y, g.v[v->destino].z);
        }
    rlEnd();
}

void nave_dibujar(int mostrar_malla)
{
    rlDisableBackfaceCulling();

    dibujar_grupo(nave_tri_rojo,   nave_tri_rojo_n,   (Color){ 235, 15, 15, 255 });
    dibujar_grupo(nave_tri_cabina, nave_tri_cabina_n, (Color){ 175, 175, 180, 255 });
    dibujar_grupo(nave_tri_oscuro, nave_tri_oscuro_n, (Color){ 60, 60, 66, 255 });

    if (mostrar_malla) dibujar_aristas();
    rlEnableBackfaceCulling();
}