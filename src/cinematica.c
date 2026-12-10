#include <stdlib.h>
#include <math.h>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "nave.h"
#include "rostro.h"
#include "heroe.h"
#include "iluminacion.h"
#include "cinematica.h"

#define ESC_ESPACIO 0
#define ESC_HANGAR  1

/* Datos de una toma dentro de la cola de escenas */
typedef struct {
    float duracion;
    int   escenario;          /* ESC_ESPACIO o ESC_HANGAR */

    /* Interpolacion de camara (inicio -> fin de la toma) */
    Vector3 cam_ini_pos;
    Vector3 cam_ini_target;
    Vector3 cam_fin_pos;
    Vector3 cam_fin_target;

    /* Spotlight animado (origen y objetivo) */
    Vector3 spot_ini_pos;
    Vector3 spot_fin_pos;
    Vector3 spot_ini_obj;
    Vector3 spot_fin_obj;

    /* Cuerpos celestes (solo en ESC_ESPACIO) */
    int     mostrar_luna_real;
    Vector3 luna_real_pos;
    float   luna_real_radio;

    int     mostrar_luna;
    Vector3 luna_ini_pos;
    Vector3 luna_fin_pos;
    float   luna_escala;
    float   luna_llegada_frac; /* fraccion [0..1] de la toma en que termina de moverse */
    int     expresion_luna;

    int     mostrar_planeta;
    Vector3 planeta_pos;
    float   planeta_radio;

    /* Personajes en escena */
    int     mostrar_heroe;
    Vector3 heroe_ini_pos;
    Vector3 heroe_fin_pos;
    float   heroe_rot_ini_z;  /* grados en +Z (0 mira -Y, 180 mira +Y) */
    float   heroe_rot_fin_z;
    float   heroe_escala;

    int     mostrar_nave;
    Vector3 nave_ini_pos;
    Vector3 nave_fin_pos;
    float   nave_rot_z;
    float   nave_roll;
    float   nave_escala_ini;
    float   nave_escala_fin;
    int     nave_flyby;       /* 1 = aceleracion exponencial de punto hasta pasar la camara */

    /* Subtitulos en proyeccion ortografica */
    const char *hablante;
    const char *linea1;
    const char *linea2;
    Color       color_hablante;
} EscenaCine;

/* Cola enlazada FIFO de escenas */
typedef struct NodoEscena {
    EscenaCine dato;
    struct NodoEscena *sig;
} NodoEscena;

typedef struct {
    NodoEscena *frente;
    NodoEscena *final;
    int n;
} ColaEscenas;

static ColaEscenas cola = { 0 };
static float t_escena = 0.0f;
static float t_total  = 0.0f;
static float duracion_total = 0.0f;
static int   total_escenas  = 0;
static int   indice_escena  = 1;
static int   malla = 0;

static void cola_encolar(ColaEscenas *c, EscenaCine e)
{
    NodoEscena *nuevo = (NodoEscena *)malloc(sizeof(NodoEscena));
    if (!nuevo) return;
    nuevo->dato = e;
    nuevo->sig  = NULL;
    if (!c->final) {
        c->frente = nuevo;
        c->final  = nuevo;
    } else {
        c->final->sig = nuevo;
        c->final = nuevo;
    }
    c->n++;
}

static int cola_desencolar(ColaEscenas *c)
{
    if (!c->frente) return 0;
    NodoEscena *tmp = c->frente;
    c->frente = tmp->sig;
    if (!c->frente) c->final = NULL;
    free(tmp);
    c->n--;
    return 1;
}

static void cola_vaciar(ColaEscenas *c)
{
    while (cola_desencolar(c));
}

static float suavizar(float u)
{
    u = Clamp(u, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

static void aplicar_expresion_actual(void)
{
    if (cola.frente) {
        rostro_set_expresion(cola.frente->dato.expresion_luna);
    }
}

void cinematica_iniciar(void)
{
    cola_vaciar(&cola);
    t_escena = 0.0f;
    t_total  = 0.0f;
    duracion_total = 0.0f;
    indice_escena  = 1;

    /* 8 tomas = 98 segundos (1 min 38 s, dentro del rango 1.5 - 3 min) */
    EscenaCine guion[] = {
        /* 1. La luna impostora se posa por delante de la luna verdadera tapandola en su totalidad */
        {
            .duracion = 14.0f,
            .escenario = ESC_ESPACIO,
            .cam_ini_pos = { 0.0f, 3.0f, 1.0f }, .cam_ini_target = { 0.0f, 11.5f, 1.0f },
            .cam_fin_pos = { 0.0f, 3.6f, 1.0f }, .cam_fin_target = { 0.0f, 11.2f, 1.0f },
            .spot_ini_pos = { -3.5f, 6.0f, 3.5f }, .spot_fin_pos = { 0.0f, 5.5f, 3.0f },
            .spot_ini_obj = {  0.0f, 11.5f, 1.0f }, .spot_fin_obj = { 0.0f, 10.5f, 1.0f },
            .mostrar_luna_real = 1, .luna_real_pos = { 0.0f, 12.4f, 1.0f }, .luna_real_radio = 1.52f,
            .mostrar_luna = 1,
            .luna_ini_pos = { 5.2f, 10.1f, 1.0f }, .luna_fin_pos = { 0.0f, 10.1f, 1.0f },
            .luna_escala = 4.7f, .luna_llegada_frac = 0.72f,
            .expresion_luna = EXP_NEUTRO,
            .hablante = "NARRADOR",
            .linea1   = "En lo profundo de la orbita, algo se deslizo frente a la Luna real.",
            .linea2   = "Una silueta impostora se poso delante hasta cubrirla por completo.",
            .color_hablante = SKYBLUE
        },
        /* 2. Alejamiento desde la luna eclipsada hacia el planeta de Mike */
        {
            .duracion = 14.0f,
            .escenario = ESC_ESPACIO,
            .cam_ini_pos = { 0.0f, 3.6f, 1.0f },  .cam_ini_target = { 0.0f, 11.2f, 1.0f },
            .cam_fin_pos = { 5.0f, -9.0f, 2.8f }, .cam_fin_target = { 0.0f, -11.0f, 0.2f },
            .spot_ini_pos = { 0.0f, 5.5f, 3.0f }, .spot_fin_pos = { 4.0f, -8.0f, 4.0f },
            .spot_ini_obj = { 0.0f, 10.5f, 1.0f }, .spot_fin_obj = { 0.0f, -15.0f, 0.0f },
            .mostrar_luna_real = 1, .luna_real_pos = { 0.0f, 12.4f, 1.0f }, .luna_real_radio = 1.52f,
            .mostrar_luna = 1,
            .luna_ini_pos = { 0.0f, 10.1f, 1.0f }, .luna_fin_pos = { 0.0f, 10.1f, 1.0f },
            .luna_escala = 4.7f, .luna_llegada_frac = 1.0f,
            .expresion_luna = EXP_ENOJADO,
            .mostrar_planeta = 1, .planeta_pos = { 0.0f, -15.0f, 0.0f }, .planeta_radio = 2.6f,
            .hablante = "LUNA IMPOSTORA",
            .linea1   = "La usurpacion esta completa. Nadie recuerda ya el astro original.",
            .linea2   = "Ahora solo falta reclamar el planeta que gira frente a mi.",
            .color_hablante = RED
        },
        /* 3. Llegada al planeta de Mike y camara posandose por detras del planeta */
        {
            .duracion = 14.0f,
            .escenario = ESC_ESPACIO,
            .cam_ini_pos = { 5.0f, -9.0f, 2.8f },  .cam_ini_target = { 0.0f, -11.0f, 0.2f },
            .cam_fin_pos = { 1.4f, -24.5f, 1.4f }, .cam_fin_target = { 0.0f, -11.5f, 0.3f },
            .spot_ini_pos = { 4.0f, -8.0f, 4.0f }, .spot_fin_pos = { -3.5f, -21.0f, 4.0f },
            .spot_ini_obj = { 0.0f, -15.0f, 0.0f }, .spot_fin_obj = { 0.0f, -15.0f, 0.0f },
            .mostrar_luna_real = 1, .luna_real_pos = { 0.0f, 12.4f, 1.0f }, .luna_real_radio = 1.52f,
            .mostrar_luna = 1,
            .luna_ini_pos = { 0.0f, 10.1f, 1.0f }, .luna_fin_pos = { 0.0f, 10.1f, 1.0f },
            .luna_escala = 4.7f, .luna_llegada_frac = 1.0f,
            .expresion_luna = EXP_ENOJADO,
            .mostrar_planeta = 1, .planeta_pos = { 0.0f, -15.0f, 0.0f }, .planeta_radio = 2.6f,
            .hablante = "NARRADOR",
            .linea1   = "Las sirenas orbitales suenan en el planeta natal de Mike Montes.",
            .linea2   = "Bajo la superficie, un hangar militar abre sus compuertas.",
            .color_hablante = SKYBLUE
        },
        /* 4. Hangar: Mike Montes en primer plano y la nave gigante por detras */
        {
            .duracion = 10.0f,
            .escenario = ESC_HANGAR,
            .cam_ini_pos = { -1.15f, -4.35f, 0.95f }, .cam_ini_target = { 0.15f, 1.6f, 0.55f },
            .cam_fin_pos = { -0.75f, -3.55f, 0.68f }, .cam_fin_target = { 0.10f, 1.2f, 0.50f },
            .spot_ini_pos = { -2.0f, -3.5f, 4.2f },   .spot_fin_pos = { 1.2f, -2.5f, 4.5f },
            .spot_ini_obj = {  0.2f,  1.5f, 0.4f },   .spot_fin_obj = { 0.4f,  3.0f, 0.4f },
            .mostrar_heroe = 1,
            .heroe_ini_pos = { -0.05f, -1.8f, 0.033f }, .heroe_fin_pos = { -0.05f, -1.8f, 0.033f },
            .heroe_rot_ini_z = 0.0f, .heroe_rot_fin_z = 0.0f, .heroe_escala = 0.72f,
            .mostrar_nave = 1,
            .nave_ini_pos = { 0.65f, 4.8f, 0.20f }, .nave_fin_pos = { 0.65f, 4.8f, 0.20f },
            .nave_rot_z = -22.0f, .nave_roll = 0.0f,
            .nave_escala_ini = 3.8f, .nave_escala_fin = 3.8f, .nave_flyby = 0,
            .hablante = "GENERAL",
            .linea1   = "Montes, escucha bien! Eso que ves alla arriba ya no es nuestra Luna.",
            .linea2   = "Su campo de energia destruyo a la primera escuadra de reconocimiento.",
            .color_hablante = ORANGE
        },
        /* 5. Plano detalle sobre la nave gigante mientras sigue la advertencia del General */
        {
            .duracion = 9.0f,
            .escenario = ESC_HANGAR,
            .cam_ini_pos = { 2.8f, 1.5f, 0.45f }, .cam_ini_target = { 0.65f, 4.8f, 0.25f },
            .cam_fin_pos = { 1.8f, 0.2f, 1.35f }, .cam_fin_target = { 0.50f, 4.6f, 0.35f },
            .spot_ini_pos = {  2.5f, 1.0f, 4.2f }, .spot_fin_pos = { -1.5f, 2.0f, 4.5f },
            .spot_ini_obj = {  0.65f, 4.8f, 0.25f }, .spot_fin_obj = { 0.65f, 4.8f, 0.25f },
            .mostrar_heroe = 1,
            .heroe_ini_pos = { -0.05f, -1.8f, 0.033f }, .heroe_fin_pos = { -0.05f, -1.8f, 0.033f },
            .heroe_rot_ini_z = 0.0f, .heroe_rot_fin_z = 0.0f, .heroe_escala = 0.72f,
            .mostrar_nave = 1,
            .nave_ini_pos = { 0.65f, 4.8f, 0.20f }, .nave_fin_pos = { 0.65f, 4.8f, 0.20f },
            .nave_rot_z = -22.0f, .nave_roll = 0.0f,
            .nave_escala_ini = 3.8f, .nave_escala_fin = 3.8f, .nave_flyby = 0,
            .hablante = "GENERAL",
            .linea1   = "Tu caza experimental es la unica nave capaz de atravesar su barrera.",
            .linea2   = "Pero una vez que cruces la orbita, no habra senial ni refuerzos.",
            .color_hablante = ORANGE
        },
        /* 6. Vuelta a primer plano de Mike Montes mientras el General termina de advertirle */
        {
            .duracion = 9.0f,
            .escenario = ESC_HANGAR,
            .cam_ini_pos = { -0.55f, -3.35f, 0.62f }, .cam_ini_target = { -0.05f, -1.5f, 0.45f },
            .cam_fin_pos = {  0.60f, -3.35f, 0.62f }, .cam_fin_target = { -0.05f, -1.5f, 0.45f },
            .spot_ini_pos = {  1.2f, -2.8f, 4.2f },   .spot_fin_pos = { -1.2f, -3.0f, 4.2f },
            .spot_ini_obj = { -0.05f, -1.8f, 0.4f },  .spot_fin_obj = { -0.05f, -1.8f, 0.4f },
            .mostrar_heroe = 1,
            .heroe_ini_pos = { -0.05f, -1.8f, 0.033f }, .heroe_fin_pos = { -0.05f, -1.8f, 0.033f },
            .heroe_rot_ini_z = 0.0f, .heroe_rot_fin_z = 0.0f, .heroe_escala = 0.72f,
            .mostrar_nave = 1,
            .nave_ini_pos = { 0.65f, 4.8f, 0.20f }, .nave_fin_pos = { 0.65f, 4.8f, 0.20f },
            .nave_rot_z = -22.0f, .nave_roll = 0.0f,
            .nave_escala_ini = 3.8f, .nave_escala_fin = 3.8f, .nave_flyby = 0,
            .hablante = "GENERAL",
            .linea1   = "Es una mision sin garantia de regreso, piloto.",
            .linea2   = "Aun estas a tiempo de abortar antes de encender motores.",
            .color_hablante = ORANGE
        },
        /* 7. Mike Montes responde y gira en su sitio hacia la nave gigante (sin patinar) */
        {
            .duracion = 10.0f,
            .escenario = ESC_HANGAR,
            .cam_ini_pos = {  0.60f, -3.35f, 0.62f }, .cam_ini_target = { -0.05f, -1.5f, 0.45f },
            .cam_fin_pos = { -0.45f, -3.65f, 1.15f }, .cam_fin_target = {  0.45f,  3.8f, 0.55f },
            .spot_ini_pos = { -1.2f, -3.0f, 4.2f },   .spot_fin_pos = { 0.5f, 2.5f, 5.2f },
            .spot_ini_obj = { -0.05f, -1.8f, 0.4f },  .spot_fin_obj = { 0.65f, 4.8f, 0.35f },
            .mostrar_heroe = 1,
            .heroe_ini_pos = { -0.05f, -1.8f, 0.033f }, .heroe_fin_pos = { -0.05f, -1.8f, 0.033f },
            .heroe_rot_ini_z = 0.0f, .heroe_rot_fin_z = 172.0f, .heroe_escala = 0.72f,
            .mostrar_nave = 1,
            .nave_ini_pos = { 0.65f, 4.8f, 0.20f }, .nave_fin_pos = { 0.65f, 4.8f, 0.20f },
            .nave_rot_z = -22.0f, .nave_roll = 0.0f,
            .nave_escala_ini = 3.8f, .nave_escala_fin = 3.8f, .nave_flyby = 0,
            .hablante = "MIKE MONTES",
            .linea1   = "No hay nada que pensar, general. Es nuestro hogar el que esta en juego.",
            .linea2   = "Abran el porton de lanzamiento... voy a recuperar la Luna.",
            .color_hablante = GREEN
        },
        /* 8. Ultima escena: plano del planeta mientras la nave crece desde un punto, pasa enorme y sale */
        {
            .duracion = 18.0f,
            .escenario = ESC_ESPACIO,
            .cam_ini_pos = { 0.0f, -12.0f, 0.7f }, .cam_ini_target = { 0.0f, 5.0f, 0.0f },
            .cam_fin_pos = { 0.0f, -12.0f, 0.7f }, .cam_fin_target = { 0.0f, 5.0f, 0.0f },
            .spot_ini_pos = { -5.0f, -8.0f, 5.0f }, .spot_fin_pos = { -5.0f, -8.0f, 5.0f },
            .spot_ini_obj = {  0.0f,  5.0f, 0.0f }, .spot_fin_obj = {  0.0f,  5.0f, 0.0f },
            .mostrar_planeta = 1, .planeta_pos = { 0.0f, 5.0f, 0.0f }, .planeta_radio = 2.6f,
            .mostrar_nave = 1,
            .nave_ini_pos = { 0.15f, 2.1f, 0.05f }, .nave_fin_pos = { 1.15f, -14.8f, 0.85f },
            .nave_rot_z = 180.0f, .nave_roll = -14.0f,
            .nave_escala_ini = 0.05f, .nave_escala_fin = 1.05f, .nave_flyby = 1,
            .hablante = "NARRADOR",
            .linea1   = "Un destello parte desde la orbita del planeta azul hacia el cosmos.",
            .linea2   = "Mike Montes acelera a maxima potencia para enfrentar a la Luna Impostora.",
            .color_hablante = SKYBLUE
        }
    };

    total_escenas = (int)(sizeof(guion) / sizeof(guion[0]));
    for (int i = 0; i < total_escenas; i++) {
        cola_encolar(&cola, guion[i]);
        duracion_total += guion[i].duracion;
    }

    aplicar_expresion_actual();
}

void cinematica_actualizar(float dt)
{
    if (!cola.frente) return;

    t_escena += dt;
    t_total  += dt;

    /* Atajo de prueba: ESPACIO o FLECHA DERECHA avanza a la siguiente escena de la cola */
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_RIGHT)) {
        t_total += (cola.frente->dato.duracion - t_escena);
        t_escena = cola.frente->dato.duracion;
    }

    while (cola.frente && t_escena >= cola.frente->dato.duracion) {
        t_escena -= cola.frente->dato.duracion;
        cola_desencolar(&cola);
        indice_escena++;
        aplicar_expresion_actual();
    }
}

static void dibujar_estrellas_fondo(void)
{
    for (int i = 0; i < 140; i++) {
        float ang  = i * 2.39996f;
        float dist = 28.0f + (i % 9) * 4.0f;
        float x = cosf(ang) * dist;
        float y = sinf(ang) * dist - 4.0f;
        float z = ((i * 23) % 31) - 15.0f;
        DrawCube((Vector3){ x, y, z }, 0.11f, 0.11f, 0.11f, (i % 3 == 0) ? SKYBLUE : RAYWHITE);
    }
}

static void dibujar_planeta_mike(Vector3 pos, float r)
{
    rlSetTexture(0);
    iluminacion_dos_caras(0);
    iluminacion_emisivo(0.0f);

    /* Oceano principal */
    iluminacion_material(0.75f, 1.00f, 0.35f, 24.0f);
    DrawSphereEx(pos, r, 24, 24, (Color){ 28, 102, 205, 255 });

    /* Continentes en relieve suave */
    iluminacion_material(0.85f, 1.00f, 0.08f, 6.0f);
    DrawSphereEx((Vector3){ pos.x - r * 0.25f, pos.y - r * 0.22f, pos.z + r * 0.16f },
                 r * 0.78f, 18, 18, (Color){ 52, 148, 82, 255 });
    DrawSphereEx((Vector3){ pos.x + r * 0.26f, pos.y - r * 0.15f, pos.z - r * 0.22f },
                 r * 0.76f, 18, 18, (Color){ 64, 158, 90, 255 });
    DrawSphereEx((Vector3){ pos.x + r * 0.12f, pos.y + r * 0.25f, pos.z + r * 0.18f },
                 r * 0.75f, 18, 18, (Color){ 58, 142, 78, 255 });

    /* Halo atmosferico tenue */
    iluminacion_emisivo(0.35f);
    DrawSphereEx(pos, r * 1.06f, 20, 20, Fade(SKYBLUE, 0.22f));
    iluminacion_emisivo(0.0f);
}

static void dibujar_escenario_hangar(void)
{
    rlSetTexture(0);
    iluminacion_dos_caras(0);
    iluminacion_emisivo(0.0f);

    /* Piso metalico del hangar (tope en Z = -0.50f) */
    iluminacion_material(0.65f, 0.90f, 0.45f, 28.0f);
    DrawCube((Vector3){ 0.0f, 3.0f, -0.62f }, 14.0f, 22.0f, 0.24f, (Color){ 48, 52, 62, 255 });

    /* Franjas amarillas de pista */
    iluminacion_material(0.80f, 1.00f, 0.15f, 10.0f);
    DrawCube((Vector3){ -2.8f, 3.2f, -0.495f }, 0.18f, 16.0f, 0.01f, (Color){ 210, 165, 35, 255 });
    DrawCube((Vector3){  3.2f, 3.2f, -0.495f }, 0.18f, 16.0f, 0.01f, (Color){ 210, 165, 35, 255 });

    /* Soportes de aterrizaje bajo la nave */
    iluminacion_material(0.50f, 0.80f, 0.40f, 16.0f);
    DrawCube((Vector3){ -1.0f, 4.8f, -0.30f }, 0.6f, 2.2f, 0.40f, (Color){ 32, 35, 42, 255 });
    DrawCube((Vector3){  2.2f, 4.8f, -0.30f }, 0.6f, 2.2f, 0.40f, (Color){ 32, 35, 42, 255 });

    /* Paredes laterales y techo */
    iluminacion_material(0.70f, 0.85f, 0.25f, 16.0f);
    DrawCube((Vector3){ -6.5f, 3.0f, 2.5f }, 0.4f, 22.0f, 6.5f, (Color){ 42, 46, 56, 255 });
    DrawCube((Vector3){  6.5f, 3.0f, 2.5f }, 0.4f, 22.0f, 6.5f, (Color){ 42, 46, 56, 255 });
    DrawCube((Vector3){  0.0f, 3.0f, 5.8f }, 13.4f, 22.0f, 0.4f, (Color){ 35, 38, 48, 255 });

    /* Columnas y vigas estructurales */
    for (int i = 0; i < 4; i++) {
        float y = -3.0f + i * 4.5f;
        DrawCube((Vector3){ -5.9f, y, 2.5f }, 0.8f, 0.7f, 6.2f, (Color){ 68, 74, 88, 255 });
        DrawCube((Vector3){  5.9f, y, 2.5f }, 0.8f, 0.7f, 6.2f, (Color){ 68, 74, 88, 255 });
        DrawCube((Vector3){  0.0f, y, 5.4f }, 12.2f, 0.7f, 0.5f, (Color){ 62, 68, 82, 255 });

        /* Luces emisivas en las vigas del techo */
        iluminacion_emisivo(0.85f);
        DrawCube((Vector3){ 0.0f, y, 5.12f }, 4.2f, 0.25f, 0.08f, (Color){ 180, 225, 255, 255 });
        iluminacion_emisivo(0.0f);
    }

    /* Marco del porton abierto al espacio al fondo */
    DrawCube((Vector3){ -4.8f, 13.5f, 2.5f }, 3.2f, 0.6f, 6.2f, (Color){ 34, 38, 46, 255 });
    DrawCube((Vector3){  4.8f, 13.5f, 2.5f }, 3.2f, 0.6f, 6.2f, (Color){ 34, 38, 46, 255 });
    DrawCube((Vector3){  0.0f, 13.5f, 4.9f }, 12.6f, 0.6f, 1.6f, (Color){ 34, 38, 46, 255 });
}

void cinematica_dibujar(void)
{
    if (!cola.frente) return;
    const EscenaCine *s = &cola.frente->dato;
    float f = suavizar(t_escena / s->duracion);

    Camera3D cam = { 0 };
    cam.position   = Vector3Lerp(s->cam_ini_pos,    s->cam_fin_pos,    f);
    cam.target     = Vector3Lerp(s->cam_ini_target, s->cam_fin_target, f);
    cam.up         = (Vector3){ 0.0f, 0.0f, 1.0f };
    cam.fovy       = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    Vector3 foco_pos = Vector3Lerp(s->spot_ini_pos, s->spot_fin_pos, f);
    Vector3 foco_obj = Vector3Lerp(s->spot_ini_obj, s->spot_fin_obj, f);
    iluminacion_camara(cam.position);
    iluminacion_spot(foco_pos, foco_obj);

    BeginMode3D(cam);
        iluminacion_empezar();

        if (s->escenario == ESC_HANGAR) {
            dibujar_escenario_hangar();
        }

        if (s->mostrar_luna_real) {
            rlSetTexture(0);
            iluminacion_dos_caras(0);
            iluminacion_emisivo(0.0f);
            iluminacion_material(0.90f, 1.00f, 0.05f, 4.0f);
            DrawSphereEx(s->luna_real_pos, s->luna_real_radio, 24, 24, (Color){ 195, 195, 205, 255 });
        }

        if (s->mostrar_planeta) {
            dibujar_planeta_mike(s->planeta_pos, s->planeta_radio);
        }

        if (s->mostrar_heroe) {
            Vector3 pos_h = Vector3Lerp(s->heroe_ini_pos, s->heroe_fin_pos, f);
            float f_rot = suavizar(Clamp((t_escena / s->duracion - 0.15f) / 0.55f, 0.0f, 1.0f));
            float rot_h = Lerp(s->heroe_rot_ini_z, s->heroe_rot_fin_z, f_rot);

            rlPushMatrix();
                rlTranslatef(pos_h.x, pos_h.y, pos_h.z);
                rlRotatef(rot_h, 0, 0, 1);
                rlRotatef(90.0f, 1, 0, 0);
                rlScalef(s->heroe_escala, s->heroe_escala, s->heroe_escala);
                heroe_dibujar(malla);
            rlPopMatrix();
        }

        if (s->mostrar_nave) {
            float p_nave = f;
            if (s->nave_flyby) {
                /* Llega al plano de la camara al 86% de la toma y sale dejando ver solo el planeta */
                float u = Clamp(t_escena / (s->duracion * 0.86f), 0.0f, 1.0f);
                p_nave = powf(u, 2.35f);
            }

            Vector3 pos_n = Vector3Lerp(s->nave_ini_pos, s->nave_fin_pos, p_nave);
            float esc_n   = Lerp(s->nave_escala_ini, s->nave_escala_fin, p_nave);
            float roll_n  = s->nave_roll * sinf(p_nave * PI);

            rlPushMatrix();
                rlTranslatef(pos_n.x, pos_n.y, pos_n.z);
                rlRotatef(s->nave_rot_z, 0, 0, 1);
                rlRotatef(roll_n, 0, 1, 0);
                rlScalef(esc_n, esc_n, esc_n);
                nave_dibujar(malla);
            rlPopMatrix();
        }

        if (s->mostrar_luna) {
            float f_luna = (s->luna_llegada_frac > 0.0f)
                           ? suavizar(Clamp((t_escena / s->duracion) / s->luna_llegada_frac, 0.0f, 1.0f))
                           : f;
            Vector3 pos_l = Vector3Lerp(s->luna_ini_pos, s->luna_fin_pos, f_luna);

            rlPushMatrix();
                rlTranslatef(pos_l.x, pos_l.y, pos_l.z);
                rlRotatef(90.0f, 1, 0, 0);
                rlScalef(s->luna_escala, s->luna_escala, s->luna_escala);
                rostro_dibujar(malla);
            rlPopMatrix();
        }

        iluminacion_terminar();

        dibujar_estrellas_fondo();
    EndMode3D();

    /* PROYECCION ORTOGRAFICA 2D (activa automaticamente tras EndMode3D) --- */
    int w = GetScreenWidth();
    int h = GetScreenHeight();

    /* Barras de cine */
    DrawRectangle(0, 0, w, 72, Fade(BLACK, 0.88f));
    DrawRectangle(0, h - 135, w, 135, Fade(BLACK, 0.88f));
    DrawRectangleLines(0, h - 135, w, 135, Fade(RAYWHITE, 0.15f));

    /* Barra superior: toma actual y tiempo transcurrido */
    int min_act = (int)t_total / 60;
    int seg_act = (int)t_total % 60;
    int min_tot = (int)duracion_total / 60;
    int seg_tot = (int)duracion_total % 60;

    DrawText(TextFormat("Toma %d/%d  |  %02d:%02d / %02d:%02d",
                        indice_escena, total_escenas, min_act, seg_act, min_tot, seg_tot),
             20, 24, 18, LIGHTGRAY);
    const char *ayuda = "P: pausa | ESPACIO: sig. toma | ENTER: combate | ESC: menu";
    DrawText(ayuda, w - MeasureText(ayuda, 16) - 20, 26, 16, GRAY);

    /* Subtitulos centrados dentro de la franja inferior */
    int ancho_hab = MeasureText(s->hablante, 22);
    DrawText(s->hablante, (w - ancho_hab) / 2, h - 120, 22, s->color_hablante);

    int ancho_l1 = MeasureText(s->linea1, 22);
    DrawText(s->linea1, (w - ancho_l1) / 2, h - 86, 22, RAYWHITE);

    if (s->linea2 && s->linea2[0] != '\0') {
        int ancho_l2 = MeasureText(s->linea2, 22);
        DrawText(s->linea2, (w - ancho_l2) / 2, h - 54, 22, RAYWHITE);
    }

    /* Linea de progreso de la cinematica al borde inferior */
    float prog = (duracion_total > 0.0f) ? Clamp(t_total / duracion_total, 0.0f, 1.0f) : 1.0f;
    DrawRectangle(0, h - 6, (int)(w * prog), 6, SKYBLUE);
}

int cinematica_terminada(void)
{
    return cola.frente == NULL;
}

void cinematica_alternar_malla(void)
{
    malla = !malla;
}

void cinematica_liberar(void)
{
    cola_vaciar(&cola);
}