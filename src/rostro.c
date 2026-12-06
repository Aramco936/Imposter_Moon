#include <stddef.h>
#include <math.h>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "grafo.h"
#include "rostro.h"

static Grafo g; //grafo del rostro
static Texture2D tex;
static int tiene_tex = 0;
static const Vector3 LUZ = { 0.25f, 0.50f, 0.83f };  // luz temporal

static Vector3 P(int i) { return (Vector3){ g.v[i].x, g.v[i].y, g.v[i].z }; }

int rostro_cargar(const char *ruta_vertices, const char *ruta_textura)
{
    if (!grafo_cargar(&g, ruta_vertices, ROSTRO_TOTAL)) return 0;
    grafo_conectar_lista(&g, rostro_conexiones, rostro_conexiones_n);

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

/* Dibuja un grupo de triangulos; con_textura usa las coordenadas h,v de cada vertice */
static void dibujar_grupo(const int (*t)[3], int n, Color c, int con_textura)
{
    if (con_textura) rlSetTexture(tex.id);
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < n; i++) {
        int idx[3] = { t[i][0], t[i][1], t[i][2] };
        Vector3 a = P(idx[0]), b = P(idx[1]), d = P(idx[2]);

        Vector3 nrm = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(d, a)));
        if (nrm.z < 0.0f) nrm = Vector3Negate(nrm);          // que la normal mire hacia afuera 
        float k = 0.35f + 0.65f * fmaxf(0.0f, Vector3DotProduct(nrm, LUZ));

        rlColor4ub((unsigned char)(c.r * k), (unsigned char)(c.g * k), (unsigned char)(c.b * k), c.a);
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
    rlDisableBackfaceCulling();

    // textura lo deja en color crema si no existe
    dibujar_grupo(rostro_tri_piel, rostro_tri_piel_n, tiene_tex ? WHITE : (Color){ 217, 173, 148, 255 }, tiene_tex);

    //cejas y boca semitransparentes
    dibujar_grupo(rostro_tri_cejas, rostro_tri_cejas_n, (Color){ 178, 153, 128, 153 }, 0);
    dibujar_grupo(rostro_tri_boca,  rostro_tri_boca_n,  (Color){ 178, 153, 128, 153 }, 0);

    //color ojos celestes 
    dibujar_grupo(rostro_tri_ojos, rostro_tri_ojos_n, (Color){ 0, 204, 255, 255 }, 0);

    if (mostrar_malla) grafo_dibujar_aristas(&g);
    rlEnableBackfaceCulling();
}