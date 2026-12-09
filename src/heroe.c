#include <math.h>
#include <stddef.h>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "grafo.h"
#include "heroe.h"
#include "iluminacion.h"

static Grafo g;
static Texture2D tex;
static int tiene_tex = 0;

static Vector3 P(int i) { return (Vector3){ g.v[i].x, g.v[i].y, g.v[i].z }; }

int heroe_cargar(const char *ruta_vertices, const char *ruta_textura)
{
    if (!grafo_cargar(&g, ruta_vertices, HEROE_TOTAL)) return 0;
    grafo_conectar_lista(&g, heroe_conexiones, heroe_conexiones_n);

    if (ruta_textura && FileExists(ruta_textura)) {
        Image img = LoadImage(ruta_textura);
        ImageFlipVertical(&img);
        tex = LoadTextureFromImage(img);
        UnloadImage(img);
    } else {
        /* Textura base sutil (no altera los colores, pero cumple el mapeo UV) */
        Image img = GenImageCellular(64, 64, 8);
        ImageColorBrightness(&img, 180);
        tex = LoadTextureFromImage(img);
        UnloadImage(img);
    }
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(tex, TEXTURE_WRAP_REPEAT);
    tiene_tex = (tex.id > 0);
    return 1;
}

static void dibujar_grupo(const int (*t)[3], int n, Color c, Vector3 centro_ref, int con_tex)
{
    if (con_tex && tiene_tex) rlSetTexture(tex.id);
    rlBegin(RL_TRIANGLES);
    rlColor4ub(c.r, c.g, c.b, c.a);
    for (int i = 0; i < n; i++) {
        int idx[3] = { t[i][0], t[i][1], t[i][2] };
        Vector3 a = P(idx[0]), b = P(idx[1]), d = P(idx[2]);

        Vector3 nrm = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(d, a)));
        Vector3 c_tri = Vector3Scale(Vector3Add(Vector3Add(a, b), d), 1.0f / 3.0f);
        if (Vector3DotProduct(nrm, Vector3Subtract(c_tri, centro_ref)) < 0.0f) {
            nrm = Vector3Negate(nrm);
        }

        rlNormal3f(nrm.x, nrm.y, nrm.z);
        for (int j = 0; j < 3; j++) {
            rlTexCoord2f(g.v[idx[j]].h, g.v[idx[j]].v);
            rlVertex3f(g.v[idx[j]].x, g.v[idx[j]].y, g.v[idx[j]].z);
        }
    }
    rlEnd();
    if (con_tex && tiene_tex) rlSetTexture(0);
}

void heroe_dibujar(int mostrar_malla)
{
    Vector3 c_cabeza = { 0.0f,  0.35f, 0.00f };
    Vector3 c_cuerpo = { 0.0f, -0.15f, 0.00f };
    Vector3 c_pies   = { 0.0f, -0.52f, 0.02f };

    iluminacion_dos_caras(1);
    rlDisableBackfaceCulling();

    /* Piel, cuello y nariz (mate) */
    iluminacion_material(0.95f, 1.00f, 0.08f, 8.0f);
    dibujar_grupo(heroe_tri_piel, heroe_tri_piel_n, (Color){ 238, 198, 174, 255 }, c_cabeza, 1);

    /* Barba gris en barbilla y quijada */
    iluminacion_material(0.95f, 0.95f, 0.05f, 4.0f);
    dibujar_grupo(heroe_tri_barba, heroe_tri_barba_n, (Color){ 175, 175, 178, 255 }, c_cabeza, 1);

    /* Cabello negro y cejas (brillo suave) */
    iluminacion_material(0.85f, 0.90f, 0.45f, 32.0f);
    dibujar_grupo(heroe_tri_pelo,  heroe_tri_pelo_n,  (Color){ 22, 22, 26, 255 }, c_cabeza, 0);
    dibujar_grupo(heroe_tri_cejas, heroe_tri_cejas_n, (Color){ 20, 20, 22, 255 }, c_cabeza, 0);

    /* Ojos blancos y pupilas oscuras (brillo pulido) */
    iluminacion_material(0.95f, 0.90f, 0.90f, 96.0f);
    dibujar_grupo(heroe_tri_ojos,    heroe_tri_ojos_n,    WHITE,                       c_cabeza, 0);
    dibujar_grupo(heroe_tri_pupilas, heroe_tri_pupilas_n, (Color){ 48, 30, 22, 255 },  c_cabeza, 0);

    /* Boca y lunar */
    iluminacion_material(0.90f, 0.90f, 0.10f, 8.0f);
    dibujar_grupo(heroe_tri_boca, heroe_tri_boca_n, (Color){ 30, 25, 25, 255 }, c_cabeza, 0);

    /* Camisa roja y manos */
    iluminacion_material(0.85f, 1.00f, 0.18f, 12.0f);
    dibujar_grupo(heroe_tri_camisa, heroe_tri_camisa_n, (Color){ 215, 38, 32, 255 }, c_cuerpo, 1);
    iluminacion_material(0.95f, 1.00f, 0.08f, 8.0f);
    dibujar_grupo(heroe_tri_manos, heroe_tri_manos_n, (Color){ 238, 198, 174, 255 }, c_cuerpo, 1);

    /* Pantalon y zapatos gris oscuro */
    iluminacion_material(0.90f, 0.95f, 0.14f, 10.0f);
    dibujar_grupo(heroe_tri_pantalon, heroe_tri_pantalon_n, (Color){ 74, 80, 88, 255 }, c_pies, 1);

    if (mostrar_malla) {
        iluminacion_material(1.0f, 1.0f, 0.0f, 1.0f);
        grafo_dibujar_aristas(&g);
    }

    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}

void heroe_liberar(void)
{
    if (tiene_tex) UnloadTexture(tex);
    grafo_liberar(&g);
}