#include <math.h>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "grafo.h"
#include "nave.h"
#include <stdio.h>
#include "iluminacion.h"

static Grafo g;                                       // grafo de la nave

// Atajo: el vertice i del grafo como Vector3 de raylib
static Vector3 P(int i) { return (Vector3){ g.v[i].x, g.v[i].y, g.v[i].z }; }

int nave_cargar(const char *ruta)
{
    if (!grafo_cargar(&g, ruta, NAVE_TOTAL)) return 0;
    grafo_conectar_lista(&g, nave_conexiones, nave_conexiones_n);
    return 1;
}

// Dibuja un grupo de triangulo
static void dibujar_grupo(const int (*t)[3], int n, Color c)
{
    rlBegin(RL_TRIANGLES);
    rlColor4ub(c.r, c.g, c.b, c.a);
    for (int i = 0; i < n; i++) {
        Vector3 a = P(t[i][0]), b = P(t[i][1]), d = P(t[i][2]);
        Vector3 nrm = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(d, a)));
        rlNormal3f(nrm.x, nrm.y, nrm.z);          /* la normal va ANTES de los vertices */
        rlVertex3f(a.x, a.y, a.z);
        rlVertex3f(b.x, b.y, b.z);
        rlVertex3f(d.x, d.y, d.z);
    }
    rlEnd();
}

//dibuja RECORRIENDO LA LISTA DE ADYACENCIA dse cada vertice
void nave_dibujar(int mostrar_malla)
{
    iluminacion_dos_caras(1);
    rlDisableBackfaceCulling();

    iluminacion_material(0.70f, 1.00f, 0.65f, 48.0f);    // casco rojo: metal satinado
    dibujar_grupo(nave_tri_rojo,   nave_tri_rojo_n,   (Color){ 235, 15, 15, 255 });

    iluminacion_material(0.50f, 0.85f, 1.00f, 128.0f);   // cabina: cristal muy pulido
    dibujar_grupo(nave_tri_cabina, nave_tri_cabina_n, (Color){ 175, 175, 180, 255 });

    iluminacion_material(0.80f, 0.90f, 0.25f, 16.0f);    // escapes y tapas: metal opaco
    dibujar_grupo(nave_tri_oscuro, nave_tri_oscuro_n, (Color){ 60, 60, 66, 255 });

    if (mostrar_malla) {
        iluminacion_material(1.0f, 1.0f, 0.0f, 1.0f);   // sin brillo especular en las lineas negras 
        grafo_dibujar_aristas(&g);
    }

    rlEnableBackfaceCulling();
}