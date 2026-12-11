#include <math.h>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "rostro.h"
#include "iluminacion.h"
#include "jugador.h"
#include "proyectiles.h"
#include "juego.h"
#include "audio.h"

/* El mundo: el suelo es el plano XY y la altura es Z.
   La nave avanza hacia +Y; la luna y los enemigos estan delante en +Y. */
#define LUNA_Y_LEJOS   22.0f
#define LUNA_Z_LEJOS    2.2f
#define LUNA_ESC_LEJOS  3.0f

#define LUNA_ESCALA     4.0f
#define LUNA_Y         12.0f
#define LUNA_Z          1.0f
#define LUNA_RADIO      1.7f
#define LUNA_BALANCEO   5.0f
#define VIDA_LUNA     300

#define DANO_DISPARO    4
#define DANO_POTENTE   18
#define DANO_ENEMIGO   10
#define DANO_ASTEROIDE 15

#define NAVE_RADIO      0.5f
#define VEL_ENEMIGO    11.0f
#define RADIO_ENEMIGO   0.12f

#define MAX_ENEMIGOS    8
#define VIDA_ENEMIGO   12
#define ENEMIGO_RADIO   0.58f
#define ENEMIGO_LIM_X   3.8f

#define MAX_ASTEROIDES 12
#define VIDA_ASTEROIDE 10
#define MAX_AROS        6
#define ARO_RADIO       0.55f
#define MAX_ESTRELLAS 120
#define DUR_TRANSICION  2.8f

/* Progresion del combate: oleadas previas, acercamiento y jefe final */
typedef enum {
    FASE_NIVEL1,
    FASE_TRANSICION,
    FASE_JEFE
} FaseCombate;

/* Nave alienigena con patrullaje bilateral y tiro dirigido */
typedef struct {
    int     activo;
    Vector3 pos;
    float   vx;
    int     vida;
    float   t_disparo;
} Enemigo;

/* Asteroide arrojado desde la luna */
typedef struct {
    int     activo;
    Vector3 pos;
    Vector3 vel;
    float   radio;
    float   rot;
    float   vel_rot;
    int     vida;
} Asteroide;

/* Aro coleccionable que recarga energia del jugador */
typedef struct {
    int     activo;
    Vector3 pos;
    float   vel_y;
    float   rot;
} AroLuz;

/* Particula de fondo para dar sensacion de avance espacial */
typedef struct {
    Vector3 pos;
    float   vel_y;
    float   tam;
    Color   col;
} Estrella;

static Camera3D cam = {
    .position   = { 0.0f, -9.0f, 4.5f },
    .target     = { 0.0f,  3.0f, 1.5f },
    .up         = { 0.0f,  0.0f, 1.0f },
    .fovy       = 45.0f,
    .projection = CAMERA_PERSPECTIVE
};

static Jugador   jugador;
static ListaProy disparos           = { 0 };
static ListaProy disparos_potentes  = { 0 };
static ListaProy disparos_enemigos  = { 0 };

static Enemigo   enemigos[MAX_ENEMIGOS];
static Asteroide asteroides[MAX_ASTEROIDES];
static AroLuz    aros[MAX_AROS];
static Estrella  estrellas[MAX_ESTRELLAS];

static FaseCombate fase = FASE_NIVEL1;
static int   oleada          = 1;
static float t_transicion    = 0.0f;
static float t_asteroide     = 1.5f;
static float t_aro           = 3.0f;

static Vector3 luna_pos      = { 0.0f, LUNA_Y_LEJOS, LUNA_Z_LEJOS };
static float   luna_escala   = LUNA_ESC_LEJOS;
static Vector3 foco          = { -4.0f, 6.0f, 3.5f };
static int     vida_luna     = VIDA_LUNA;
static int     categoria_prev = -1;
static float   tiempo        = 0.0f;
static float   t_disparo_luna = 2.0f;
static int     malla         = 0;

/* Distribuye estrellas por encima y debajo del plano de combate */
static void iniciar_estrellas(void)
{
    for (int i = 0; i < MAX_ESTRELLAS; i++) {
        float x = (float)GetRandomValue(-180, 180) / 10.0f;
        float y = (float)GetRandomValue(-100, 320) / 10.0f;
        float z = (i % 2 == 0)
                  ? (float)GetRandomValue(-70, -20) / 10.0f
                  : (float)GetRandomValue(35, 110) / 10.0f;
        estrellas[i].pos   = (Vector3){ x, y, z };
        estrellas[i].vel_y = 2.0f + (float)GetRandomValue(10, 45) / 10.0f;
        estrellas[i].tam   = 0.04f + (float)GetRandomValue(1, 4) * 0.015f;
        estrellas[i].col   = (i % 4 == 0) ? Fade(SKYBLUE, 0.70f) : Fade(RAYWHITE, 0.55f);
    }
}

/* Coloca una formacion de naves alienigenas segun el numero de oleada */
static void lanzar_oleada(int num)
{
    for (int i = 0; i < MAX_ENEMIGOS; i++) enemigos[i].activo = 0;

    int cantidad = (num == 1) ? 4 : 6;
    for (int i = 0; i < cantidad; i++) {
        float x = -3.0f + (6.0f * i) / (float)(cantidad - 1);
        float y = (i % 2 == 0) ? 8.2f : 10.4f;
        enemigos[i].activo    = 1;
        enemigos[i].pos       = (Vector3){ x, y, 0.0f };
        enemigos[i].vx        = ((i % 2 == 0) ? 1.0f : -1.0f) * (2.0f + 0.35f * num);
        enemigos[i].vida      = VIDA_ENEMIGO;
        enemigos[i].t_disparo = 0.8f + 0.45f * i;
    }
}

static int contar_enemigos(void)
{
    int c = 0;
    for (int i = 0; i < MAX_ENEMIGOS; i++) {
        if (enemigos[i].activo) c++;
    }
    return c;
}

/* Crea un asteroide desde la posicion de la luna hacia el corredor de vuelo */
static void generar_asteroide(void)
{
    for (int i = 0; i < MAX_ASTEROIDES; i++) {
        if (!asteroides[i].activo) {
            float dest_x = (float)GetRandomValue(-28, 28) / 10.0f;
            float dx = (dest_x - luna_pos.x) * 0.25f;
            asteroides[i].activo  = 1;
            asteroides[i].pos     = (Vector3){ luna_pos.x + (float)GetRandomValue(-20, 20) / 10.0f,
                                               luna_pos.y - 1.5f, 0.0f };
            asteroides[i].vel     = (Vector3){ dx, -7.2f - (float)GetRandomValue(0, 25) / 10.0f, 0.0f };
            asteroides[i].radio   = 0.35f + (float)GetRandomValue(0, 20) / 100.0f;
            asteroides[i].rot     = (float)GetRandomValue(0, 360);
            asteroides[i].vel_rot = (float)GetRandomValue(60, 150);
            asteroides[i].vida    = VIDA_ASTEROIDE;
            return;
        }
    }
}

/* Lanza un aro de luz en un carril aleatorio delante del jugador */
static void generar_aro(void)
{
    for (int i = 0; i < MAX_AROS; i++) {
        if (!aros[i].activo) {
            aros[i].activo = 1;
            aros[i].pos    = (Vector3){ (float)GetRandomValue(-24, 24) / 10.0f, 14.5f, 0.0f };
            aros[i].vel_y  = -5.2f;
            aros[i].rot    = 0.0f;
            return;
        }
    }
}

/* Reinicia entidades, proyectiles y contadores al comenzar o reintentar */
void juego_reiniciar(void)
{
    jugador_iniciar(&jugador);
    proy_vaciar(&disparos);
    proy_vaciar(&disparos_potentes);
    proy_vaciar(&disparos_enemigos);

    for (int i = 0; i < MAX_ASTEROIDES; i++) asteroides[i].activo = 0;
    for (int i = 0; i < MAX_AROS; i++)       aros[i].activo = 0;

    fase           = FASE_NIVEL1;
    oleada         = 1;
    t_transicion   = 0.0f;
    t_asteroide    = 1.4f;
    t_aro          = 2.8f;

    vida_luna      = VIDA_LUNA;
    categoria_prev = -1;
    tiempo         = 0.0f;
    t_disparo_luna = 2.0f;
    luna_pos       = (Vector3){ 0.0f, LUNA_Y_LEJOS, LUNA_Z_LEJOS };
    luna_escala    = LUNA_ESC_LEJOS;

    rostro_set_expresion(EXP_NEUTRO);
    lanzar_oleada(1);
    iniciar_estrellas();
}

void juego_alternar_malla(void) { malla = !malla; }

/* Devuelve 1 al vencer al jefe, -1 cuando la nave termina de desplomarse, 0 en curso */
int juego_resultado(void)
{
    if (fase == FASE_JEFE && vida_luna <= 0) return 1;
    if (jugador.vida <= 0 && jugador.pos.z <= -2.5f) return -1;
    return 0;
}

/* Actualiza el fondo, jugador, objetos de nivel y la maquina de fases del combate */
void juego_actualizar(float dt)
{
    tiempo += dt;

    for (int i = 0; i < MAX_ESTRELLAS; i++) {
        estrellas[i].pos.y -= estrellas[i].vel_y * dt;
        if (estrellas[i].pos.y < -10.0f) estrellas[i].pos.y = 32.0f;
    }

    jugador_actualizar(&jugador, dt);
    if (jugador.vida > 0) {
        jugador_disparar(&jugador, &disparos, dt);
        jugador_disparar_potente(&jugador, &disparos_potentes);
    }

    proy_actualizar(&disparos, dt);
    proy_actualizar(&disparos_potentes, dt);
    proy_actualizar(&disparos_enemigos, dt);

    /* Aros de luz para cargar el ataque potente */
    t_aro -= dt;
    if (t_aro <= 0.0f && fase != FASE_TRANSICION) {
        generar_aro();
        t_aro = 4.6f;
    }
    for (int i = 0; i < MAX_AROS; i++) {
        if (!aros[i].activo) continue;
        aros[i].pos.y += aros[i].vel_y * dt;
        aros[i].rot   += 90.0f * dt;
        if (aros[i].pos.y < -3.0f) { aros[i].activo = 0; continue; }

        if (jugador.vida > 0) {
            float dx = aros[i].pos.x - jugador.pos.x;
            float dy = aros[i].pos.y - jugador.pos.y;
            float suma = NAVE_RADIO + ARO_RADIO;
            if (dx * dx + dy * dy < suma * suma) {
                jugador_recargar_energia(&jugador, ENERGIA_POR_ARO);
                audio_aro();
                aros[i].activo = 0;
            }
        }
    }

    /* Asteroides lanzados por la luna */
    if (fase != FASE_TRANSICION) {
        t_asteroide -= dt;
        if (t_asteroide <= 0.0f) {
            generar_asteroide();
            t_asteroide = (fase == FASE_NIVEL1) ? 1.7f : 3.6f;
        }
    }
    for (int i = 0; i < MAX_ASTEROIDES; i++) {
        if (!asteroides[i].activo) continue;
        asteroides[i].pos = Vector3Add(asteroides[i].pos, Vector3Scale(asteroides[i].vel, dt));
        asteroides[i].rot += asteroides[i].vel_rot * dt;
        if (asteroides[i].pos.y < -3.5f) { asteroides[i].activo = 0; continue; }

        int g1 = proy_colision_circulo(&disparos, asteroides[i].pos.x, asteroides[i].pos.y, asteroides[i].radio);
        int g2 = proy_colision_circulo(&disparos_potentes, asteroides[i].pos.x, asteroides[i].pos.y, asteroides[i].radio);
        asteroides[i].vida -= g1 * DANO_DISPARO + g2 * DANO_POTENTE;
        if (asteroides[i].vida <= 0) { 
            audio_explosion();
            asteroides[i].activo = 0; 
            continue; 
        }

        if (jugador.vida > 0) {
            float dx = asteroides[i].pos.x - jugador.pos.x;
            float dy = asteroides[i].pos.y - jugador.pos.y;
            float suma = NAVE_RADIO + asteroides[i].radio;
            if (dx * dx + dy * dy < suma * suma) {
                jugador_recibir_dano(&jugador, DANO_ASTEROIDE);
                asteroides[i].activo = 0;
            }
        }
    }

    if (fase == FASE_NIVEL1) {
        luna_pos.x = 1.6f * sinf(tiempo * 0.4f);

        for (int i = 0; i < MAX_ENEMIGOS; i++) {
            if (!enemigos[i].activo) continue;

            /* Movimiento bilateral */
            enemigos[i].pos.x += enemigos[i].vx * dt;
            if (enemigos[i].pos.x > ENEMIGO_LIM_X) {
                enemigos[i].pos.x = ENEMIGO_LIM_X;
                enemigos[i].vx = -fabsf(enemigos[i].vx);
            } else if (enemigos[i].pos.x < -ENEMIGO_LIM_X) {
                enemigos[i].pos.x = -ENEMIGO_LIM_X;
                enemigos[i].vx = fabsf(enemigos[i].vx);
            }

            /* Ataque dirigido hacia el jugador */
            enemigos[i].t_disparo -= dt;
            if (enemigos[i].t_disparo <= 0.0f && jugador.vida > 0) {
                Vector3 dir = {
                    jugador.pos.x - enemigos[i].pos.x,
                    jugador.pos.y - enemigos[i].pos.y,
                    0.0f
                };
                dir = Vector3Scale(Vector3Normalize(dir), VEL_ENEMIGO);
                proy_disparar(&disparos_enemigos, enemigos[i].pos, dir, RADIO_ENEMIGO);
                enemigos[i].t_disparo = 2.1f + (float)GetRandomValue(0, 9) / 10.0f;
            }

            int g1 = proy_colision_circulo(&disparos, enemigos[i].pos.x, enemigos[i].pos.y, ENEMIGO_RADIO);
            int g2 = proy_colision_circulo(&disparos_potentes, enemigos[i].pos.x, enemigos[i].pos.y, ENEMIGO_RADIO);
            enemigos[i].vida -= g1 * DANO_DISPARO + g2 * DANO_POTENTE;
            if (enemigos[i].vida <= 0) {
                audio_explosion();
                enemigos[i].activo = 0;
            }
        }

        if (contar_enemigos() == 0) {
            if (oleada == 1) {
                oleada = 2;
                lanzar_oleada(2);
            } else {
                fase = FASE_TRANSICION;
                t_transicion = 0.0f;
                proy_vaciar(&disparos_enemigos);
                for (int i = 0; i < MAX_ASTEROIDES; i++) asteroides[i].activo = 0;
                rostro_set_expresion(EXP_ENOJADO);
            }
        }
    } else if (fase == FASE_TRANSICION) {
        /* Acerca suavemente la luna desde el fondo hasta la posicion de jefe */
        t_transicion += dt;
        float u = Clamp(t_transicion / DUR_TRANSICION, 0.0f, 1.0f);
        float s = u * u * (3.0f - 2.0f * u);
        luna_pos.x  = Lerp(luna_pos.x, 0.0f, s);
        luna_pos.y  = Lerp(LUNA_Y_LEJOS, LUNA_Y, s);
        luna_pos.z  = Lerp(LUNA_Z_LEJOS, LUNA_Z, s);
        luna_escala = Lerp(LUNA_ESC_LEJOS, LUNA_ESCALA, s);

        if (u >= 1.0f) {
            fase = FASE_JEFE;
            tiempo = 0.0f;
            t_disparo_luna = 1.5f;
            rostro_set_expresion(EXP_NEUTRO);
        }
    } else {
        /* Combate contra el jefe: Luna Impostora */
        if (IsKeyPressed(KEY_ONE))   rostro_set_expresion(EXP_NEUTRO);
        if (IsKeyPressed(KEY_TWO))   rostro_set_expresion(EXP_FELIZ);
        if (IsKeyPressed(KEY_THREE)) rostro_set_expresion(EXP_ENOJADO);
        if (IsKeyPressed(KEY_FOUR))  rostro_set_expresion(EXP_TRISTE);

        luna_pos.x = LUNA_BALANCEO * sinf(tiempo * 0.6f);
        int pct = vida_luna * 100 / VIDA_LUNA;
        if (vida_luna > 0) {
            t_disparo_luna -= dt;
            if (t_disparo_luna <= 0.0f && jugador.vida > 0) {
                Vector3 boca = { luna_pos.x, LUNA_Y - 1.2f, 0.2f };
                Vector3 dir  = { jugador.pos.x - boca.x, jugador.pos.y - boca.y, 0.0f };
                dir = Vector3Scale(Vector3Normalize(dir), 15.0f);
                proy_disparar(&disparos_enemigos, boca, dir, RADIO_ENEMIGO);
                t_disparo_luna = (pct > 60) ? 1.6f : (pct > 25) ? 1.0f : 0.6f;
            }
        }

        if (vida_luna > 0) {
            int g1 = proy_colision_circulo(&disparos, luna_pos.x, luna_pos.y, LUNA_RADIO);
            int g2 = proy_colision_circulo(&disparos_potentes, luna_pos.x, luna_pos.y, LUNA_RADIO);
            vida_luna -= g1 * DANO_DISPARO + g2 * DANO_POTENTE;
            if (vida_luna < 0) {
                vida_luna = 0;
                audio_explosion();
            }
        }

        /* Cambia la expresion del rostro segun la vida restante de la luna */
        pct = vida_luna * 100 / VIDA_LUNA;
        int categoria = (pct > 60) ? EXP_NEUTRO : (pct > 25) ? EXP_ENOJADO : EXP_TRISTE;
        if (categoria != categoria_prev) {
            rostro_set_expresion(categoria);
            categoria_prev = categoria;
        }
    }

    if (jugador.vida > 0) {
        int impactos = proy_colision_circulo(&disparos_enemigos, jugador.pos.x, jugador.pos.y, NAVE_RADIO);
        for (int i = 0; i < impactos; i++) jugador_recibir_dano(&jugador, DANO_ENEMIGO);
    }
}

/* Geometria simple con iluminacion para las naves alienigenas */
static void dibujar_nave_alien(const Enemigo *e)
{
    rlSetTexture(0);
    iluminacion_dos_caras(0);
    iluminacion_emisivo(0.0f);

    rlPushMatrix();
        rlTranslatef(e->pos.x, e->pos.y, e->pos.z);
        rlRotatef(e->vx * 7.0f, 0, 1, 0);

        /* Casco alienigena */
        iluminacion_material(0.75f, 1.00f, 0.55f, 36.0f);
        DrawCylinderEx((Vector3){ 0.0f, 0.0f, -0.10f },
                       (Vector3){ 0.0f, 0.0f,  0.10f },
                       0.46f, 0.30f, 8, (Color){ 90, 48, 130, 255 });

        /* Alas laterales */
        iluminacion_material(0.70f, 0.95f, 0.40f, 24.0f);
        DrawCube((Vector3){ 0.0f, 0.05f, 0.0f }, 1.25f, 0.24f, 0.07f, (Color){ 46, 158, 92, 255 });

        /* Cabina brillante */
        iluminacion_emisivo(0.75f);
        DrawSphereEx((Vector3){ 0.0f, -0.05f, 0.12f }, 0.19f, 10, 10, (Color){ 110, 255, 165, 255 });
        iluminacion_emisivo(0.0f);
    rlPopMatrix();

    if (malla) {
        DrawSphereWires(e->pos, ENEMIGO_RADIO, 6, 8, Fade(RAYWHITE, 0.45f));
    }
}

static void dibujar_asteroide(const Asteroide *a)
{
    rlSetTexture(0);
    iluminacion_dos_caras(0);
    iluminacion_emisivo(0.0f);
    iluminacion_material(0.90f, 1.00f, 0.06f, 4.0f);

    rlPushMatrix();
        rlTranslatef(a->pos.x, a->pos.y, a->pos.z);
        rlRotatef(a->rot, 0.4f, 1.0f, 0.2f);
        DrawSphereEx((Vector3){ 0.0f, 0.0f, 0.0f }, a->radio, 6, 5, (Color){ 125, 112, 102, 255 });
    rlPopMatrix();
}

/* Anillo segmentado con parpadeo de color para hacerlo visible en el espacio */
static void dibujar_aro_luz(const AroLuz *aro)
{
    const int segs = 16;
    Color col = ((int)(tiempo * 8.0f) % 2 == 0) ? GOLD : SKYBLUE;

    for (int i = 0; i < segs; i++) {
        float a1 = (2.0f * PI * i) / segs + aro->rot * DEG2RAD;
        float a2 = (2.0f * PI * (i + 1)) / segs + aro->rot * DEG2RAD;
        Vector3 p1 = {
            aro->pos.x + cosf(a1) * ARO_RADIO,
            aro->pos.y,
            aro->pos.z + sinf(a1) * ARO_RADIO
        };
        Vector3 p2 = {
            aro->pos.x + cosf(a2) * ARO_RADIO,
            aro->pos.y,
            aro->pos.z + sinf(a2) * ARO_RADIO
        };
        DrawCylinderEx(p1, p2, 0.055f, 0.055f, 6, col);
    }
}

/* Renderiza la escena 3D (modelos con shader y efectos sin luz) mas el HUD 2D */
void juego_dibujar(int con_hud)
{
    iluminacion_camara(cam.position);
    iluminacion_spot(foco, luna_pos);

    BeginMode3D(cam);
        iluminacion_empezar();

        jugador_dibujar(&jugador, malla);

        for (int i = 0; i < MAX_ENEMIGOS; i++) {
            if (enemigos[i].activo) dibujar_nave_alien(&enemigos[i]);
        }

        for (int i = 0; i < MAX_ASTEROIDES; i++) {
            if (asteroides[i].activo) dibujar_asteroide(&asteroides[i]);
        }

        rlPushMatrix();
            rlTranslatef(luna_pos.x, luna_pos.y, luna_pos.z);
            rlRotatef(90.0f, 1, 0, 0);
            rlScalef(luna_escala, luna_escala, luna_escala);
            rostro_dibujar(malla);
        rlPopMatrix();

        iluminacion_terminar();

        /* Elementos autoiluminados fuera del shader */
        proy_dibujar(&disparos, SKYBLUE);
        proy_dibujar(&disparos_potentes, GOLD);
        proy_dibujar(&disparos_enemigos, ORANGE);

        for (int i = 0; i < MAX_AROS; i++) {
            if (aros[i].activo) dibujar_aro_luz(&aros[i]);
        }

        for (int i = 0; i < MAX_ESTRELLAS; i++) {
            DrawCube(estrellas[i].pos, estrellas[i].tam, estrellas[i].tam, estrellas[i].tam, estrellas[i].col);
        }

        /* Limites discretos de la zona de vuelo */
        Color borde = Fade(SKYBLUE, 0.18f);
        Vector3 a = { -LIMITE_X, LIMITE_Y_MIN, -0.45f }, b = {  LIMITE_X, LIMITE_Y_MIN, -0.45f };
        Vector3 c = {  LIMITE_X, LIMITE_Y_MAX, -0.45f }, d = { -LIMITE_X, LIMITE_Y_MAX, -0.45f };
        DrawLine3D(a, b, borde); DrawLine3D(b, c, borde);
        DrawLine3D(c, d, borde); DrawLine3D(d, a, borde);
    EndMode3D();

    if (con_hud) {
        /* Vida de Mike Montes */
        DrawText("Mike Montes", 20, 12, 20, RAYWHITE);
        DrawRectangle(20, 40, 220, 18, (Color){ 0, 60, 0, 255 });
        DrawRectangle(20, 40, 220 * jugador.vida / VIDA_JUGADOR, 18, GREEN);
        DrawRectangleLines(20, 40, 220, 18, RAYWHITE);

        /* Barra de energia cargada con aros de luz */
        int lleno = (jugador.energia >= ENERGIA_MAX);
        DrawText(lleno ? "Ataque potente LISTO [E / SHIFT]" : "Energia (aros de luz)",
                 20, 66, 16, lleno ? GOLD : LIGHTGRAY);
        DrawRectangle(20, 88, 220, 14, (Color){ 20, 35, 55, 255 });
        DrawRectangle(20, 88, 220 * jugador.energia / ENERGIA_MAX, 14, lleno ? GOLD : SKYBLUE);
        DrawRectangleLines(20, 88, 220, 14, RAYWHITE);

        if (fase == FASE_NIVEL1) {
            DrawText(TextFormat("NIVEL 1 - OLEADA %d/2", oleada), 320, 14, 22, YELLOW);
            DrawText(TextFormat("Naves alienigenas restantes: %d", contar_enemigos()), 320, 42, 18, RAYWHITE);
        } else if (fase == FASE_TRANSICION) {
            const char *aviso = "NIVEL 2: LA LUNA IMPOSTORA SE ACERCA!";
            DrawText(aviso, (GetScreenWidth() - MeasureText(aviso, 28)) / 2, 210, 28, ORANGE);
        } else {
            DrawText("NIVEL 2: Luna impostora", 320, 12, 20, RAYWHITE);
            DrawRectangle(320, 40, 300, 18, (Color){ 70, 0, 0, 255 });
            DrawRectangle(320, 40, 300 * vida_luna / VIDA_LUNA, 18, RED);
            DrawRectangleLines(320, 40, 300, 18, RAYWHITE);
        }

        DrawText("WASD/flechas: mover | ESPACIO: disparar | E/SHIFT: ataque potente | P: pausa | M: malla",
                 10, 870, 16, RAYWHITE);
    }
}