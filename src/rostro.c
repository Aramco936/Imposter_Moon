#include <stddef.h>
#include <math.h>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <string.h>
#include "grafo.h"
#include "rostro.h"
#include "iluminacion.h"

//pa los cambios de expresion
#define DURACION_MORPH 0.2f              //segundos que dura el cambio

static float base[ROSTRO_TOTAL][3];      //posiciones neutras
static float origen[ROSTRO_TOTAL][3];    //posiciones al iniciar el cambio
static float destino[ROSTRO_TOTAL][3];   // posiciones al terminar el cambio
static float t_morph = 1.0f;             // progreso: 0 = inicio, 1 = terminado
static int   exp_actual = EXP_NEUTRO;

static Grafo g; //grafo del rostro
static Texture2D tex;
static int tiene_tex = 0;
static int dos_caras = 0;

static Vector3 P(int i) { return (Vector3){ g.v[i].x, g.v[i].y, g.v[i].z }; }

int rostro_cargar(const char *ruta_vertices, const char *ruta_textura)
{
    if (!grafo_cargar(&g, ruta_vertices, ROSTRO_TOTAL)) return 0;
    grafo_conectar_lista(&g, rostro_conexiones, rostro_conexiones_n);

    for (int i = 0; i < ROSTRO_TOTAL; i++) {          //guarda la cara neutra
        base[i][0] = g.v[i].x;
        base[i][1] = g.v[i].y;
        base[i][2] = g.v[i].z;
    }
    memcpy(origen,  base, sizeof(base));
    memcpy(destino, base, sizeof(base));

    if (FileExists(ruta_textura)) {
        Image img = LoadImage(ruta_textura);
        ImageFlipVertical(&img);                  // tu stbi_set_flip_vertically_on_load 
        tex = LoadTextureFromImage(img);
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);   // suaviza, como tu GL_LINEAR 
        SetTextureWrap(tex, TEXTURE_WRAP_CLAMP);  
        UnloadImage(img);
        tiene_tex = 1;
    } else {
        TraceLog(LOG_WARNING, "No se encontro la textura %s (se usa color solido)", ruta_textura);
    }
    return 1;
}

void rostro_set_expresion(int e)
{
    if (e == exp_actual && t_morph >= 1.0f) return;   // ya esta en esa expresion 

    for (int i = 0; i < ROSTRO_TOTAL; i++) {          // parte de donde esta AHORA 
        origen[i][0] = g.v[i].x;
        origen[i][1] = g.v[i].y;
        origen[i][2] = g.v[i].z;
    }
    memcpy(destino, base, sizeof(base));              // neutro
    rostro_objetivo_expresion(e, destino);            // mas los cambios de e 
    exp_actual = e;
    t_morph = 0.0f;                                   //empieza la transicion
}

void rostro_actualizar(float dt)
{
    if (t_morph >= 1.0f) return;                      // nada que animar

    t_morph += dt / DURACION_MORPH;                   //avanza segun el tiempo real
    if (t_morph > 1.0f) t_morph = 1.0f;

    float s = t_morph * t_morph * (3.0f - 2.0f * t_morph);   //suaviza inicio y final
    for (int i = 0; i < ROSTRO_TOTAL; i++) {
        g.v[i].x = origen[i][0] + (destino[i][0] - origen[i][0]) * s;
        g.v[i].y = origen[i][1] + (destino[i][1] - origen[i][1]) * s;
        g.v[i].z = origen[i][2] + (destino[i][2] - origen[i][2]) * s;
    }
}

int rostro_expresion() { return exp_actual;}

/* Dibuja un grupo de triangulos; con_textura usa las coordenadas h,v de cada vertice */
static void dibujar_grupo(const int (*t)[3], int n, Color c, int con_textura)
{
    if (con_textura) rlSetTexture(tex.id);
    rlBegin(RL_TRIANGLES);
    rlColor4ub(c.r, c.g, c.b, c.a);
    for (int i = 0; i < n; i++) {
        int idx[3] = { t[i][0], t[i][1], t[i][2] };
        Vector3 a = P(idx[0]), b = P(idx[1]), d = P(idx[2]);

        Vector3 nrm = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(d, a)));
        if (nrm.z < 0.0f) nrm = Vector3Negate(nrm);          /* que la normal mire hacia afuera */

        rlNormal3f(nrm.x, nrm.y, nrm.z);
        for (int j = 0; j < 3; j++) {
            rlTexCoord2f(g.v[idx[j]].h, g.v[idx[j]].v);
            rlVertex3f(g.v[idx[j]].x, g.v[idx[j]].y, g.v[idx[j]].z);
        }
    }
    rlEnd();
    if (con_textura) rlSetTexture(0);
}

void rostro_dibujar(int mostrar_malla)
{
    iluminacion_dos_caras(dos_caras);    /* antes decia iluminacion_dos_caras(0); */
    rlDisableBackfaceCulling();

    // textura lo deja en color crema si no existe
    iluminacion_material(1.00f, 1.00f, 0.06f, 4.0f); // roca lunar mate 
    dibujar_grupo(rostro_tri_piel, rostro_tri_piel_n, tiene_tex ? WHITE : (Color){ 217, 173, 148, 255 }, tiene_tex);

    //cejas y boca semitransparentes
    iluminacion_material(1.00f, 0.95f, 0.04f, 4.0f); // rasgos opacos 
    dibujar_grupo(rostro_tri_cejas, rostro_tri_cejas_n, (Color){ 178, 153, 128, 153 }, 0);
    dibujar_grupo(rostro_tri_boca,  rostro_tri_boca_n,  (Color){ 178, 153, 128, 153 }, 0);

    //color ojos celestes y emisivos
    iluminacion_material(0.25f, 0.45f, 0.95f, 96.0f);
    iluminacion_emisivo(0.90f);
    dibujar_grupo(rostro_tri_ojos, rostro_tri_ojos_n, (Color){ 0, 204, 255, 255 }, 0);
    iluminacion_emisivo(0.0f);

    if (mostrar_malla) {
        iluminacion_material(1.0f, 1.0f, 0.0f, 1.0f);  // sin especular en las lineas
        grafo_dibujar_aristas(&g);
    }
    rlEnableBackfaceCulling();
}

void rostro_alternar_caras(void) { dos_caras = !dos_caras; }
int  rostro_dos_caras(void)      { return dos_caras; }