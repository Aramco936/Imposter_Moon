#include <math.h>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "rostro.h"
#include "iluminacion.h"
#include "jugador.h"
#include "proyectiles.h"
#include "juego.h"

/* El mundo: el suelo es el plano XY y la altura es Z.
La nave avanza hacia +Y; la luna esta al fondo, en +Y, mirando hacia la nave. */
#define LUNA_ESCALA     4.0f
#define LUNA_Y         12.0f
#define LUNA_Z          1.0f
#define LUNA_RADIO      1.7f    // radio de colision (circulo en el plano XY)
#define LUNA_BALANCEO   5.0f    // cuanto se mueve de lado a lado (0 = quieta) 
#define VIDA_LUNA     300
#define DANO_DISPARO    4

#define NAVE_RADIO      0.5f    // radio de colision de la nave
#define DANO_ENEMIGO   10
#define VEL_ENEMIGO     15.0f
#define RADIO_ENEMIGO   0.12f

static Camera3D cam = {
    .position   = { 0.0f, -9.0f, 4.5f },   // detras y arriba de la nave
    .target     = { 0.0f,  3.0f, 1.5f },   // mirando hacia la luna
    .up         = { 0.0f,  0.0f, 1.0f },   // la altura es Z
    .fovy       = 45.0f,
    .projection = CAMERA_PERSPECTIVE
};

static Jugador   jugador;
static ListaProy disparos     = { 0 };     // proyectiles de la nave */
static ListaProy disparos_luna = { 0 };    // los de la luna
static Vector3   luna_pos = { 0.0f, LUNA_Y, LUNA_Z };
static Vector3   foco     = { -4.0f, 6.0f, 3.5f };     // spotlight delante de la luna
static int   vida_luna      = VIDA_LUNA;
static int   categoria_prev = -1;                       // para cambiar de expresion solo al cruzar un umbral
static float tiempo         = 0.0f;                     // segundos de combate
static float t_disparo_luna = 2.0f;                     // cuenta regresiva para el siguiente ataque 
static int   malla          = 0;

void juego_reiniciar(void)
{
    jugador_iniciar(&jugador);
    proy_vaciar(&disparos);
    proy_vaciar(&disparos_luna);
    vida_luna = VIDA_LUNA;
    categoria_prev = -1;
    tiempo = 0.0f;
    t_disparo_luna = 2.0f;
    luna_pos.x = 0.0f;
}

void juego_alternar_malla(void) { malla = !malla; }

int juego_resultado(void)
{
    if (vida_luna <= 0) return 1;
    if (jugador.vida <= 0) return -1;
    return 0;
}

void juego_actualizar(float dt)
{
    tiempo += dt;

    // teclas de prueba para ver las expresiones
    if (IsKeyPressed(KEY_ONE))   rostro_set_expresion(EXP_NEUTRO);
    if (IsKeyPressed(KEY_TWO))   rostro_set_expresion(EXP_FELIZ);
    if (IsKeyPressed(KEY_THREE)) rostro_set_expresion(EXP_ENOJADO);
    if (IsKeyPressed(KEY_FOUR))  rostro_set_expresion(EXP_TRISTE);

    /* --- la nave --- */
    jugador_actualizar(&jugador, dt);
    if (vida_luna > 0) jugador_disparar(&jugador, &disparos, dt);

    /* la luna se balancea y ataca. Ataca mas rapido mientras menos vida le queda */
    luna_pos.x = LUNA_BALANCEO * sinf(tiempo * 0.6f);
    int pct = vida_luna * 100 / VIDA_LUNA;
    if (vida_luna > 0) {
        t_disparo_luna -= dt;
        if (t_disparo_luna <= 0.0f) {
            Vector3 boca = { luna_pos.x, LUNA_Y - 1.2f, 0.2f };          //de donde sale el disparo
            Vector3 dir  = { jugador.pos.x - boca.x, jugador.pos.y - boca.y, 0.0f };
            dir = Vector3Scale(Vector3Normalize(dir), VEL_ENEMIGO);      //apunta a donde esta la nave AHORA
            proy_disparar(&disparos_luna, boca, dir, RADIO_ENEMIGO);
            t_disparo_luna = (pct > 60) ? 1.6f : (pct > 25) ? 1.0f : 0.6f;
        }
    }

    /*movimiento de los proyectiles  */
    proy_actualizar(&disparos, dt);
    proy_actualizar(&disparos_luna, dt);

    /*colisiones */
    int golpes = proy_colision_circulo(&disparos, luna_pos.x, luna_pos.y, LUNA_RADIO);
    vida_luna -= golpes * DANO_DISPARO;
    if (vida_luna < 0) vida_luna = 0;

    int impactos = proy_colision_circulo(&disparos_luna, jugador.pos.x, jugador.pos.y, NAVE_RADIO);
    for (int i = 0; i < impactos; i++) jugador_recibir_dano(&jugador, DANO_ENEMIGO);

    /* La expresion de la luna depende de su vida: neutra, enojada y triste */
    pct = vida_luna * 100 / VIDA_LUNA;
    int categoria = (pct > 60) ? EXP_NEUTRO : (pct > 25) ? EXP_ENOJADO : EXP_TRISTE;
    if (categoria != categoria_prev) { rostro_set_expresion(categoria); categoria_prev = categoria; }
}

void juego_dibujar(int con_hud)
{
    iluminacion_camara(cam.position);
    iluminacion_spot(foco, luna_pos);              // el foco apunta al centro de la luna

    BeginMode3D(cam);
        iluminacion_empezar();                     // a partir de aqui se usa el shader 

        jugador_dibujar(&jugador, malla);          //nave

        rlPushMatrix();                            //la luna
            rlTranslatef(luna_pos.x, luna_pos.y, luna_pos.z);
            rlRotatef(90.0f, 1, 0, 0);             //su cara pasa de mirar +Z a mirar -Y
            rlScalef(LUNA_ESCALA, LUNA_ESCALA, LUNA_ESCALA);
            rostro_dibujar(malla);
        rlPopMatrix();

        iluminacion_terminar();                    // aqui se deja de usar el shader

        proy_dibujar(&disparos, SKYBLUE);          //disparos
        proy_dibujar(&disparos_luna, ORANGE);

        /* Referencias*/
        rlPushMatrix();
            rlTranslatef(0.0f, 0.0f, -0.5f);
            rlRotatef(90.0f, 1, 0, 0);             //DrawGrid dibuja en XZ; lo giramos al plano XY
            DrawGrid(30, 1.0f);
        rlPopMatrix();
        DrawSphere(foco, 0.2f, YELLOW);

        Vector3 a = { -LIMITE_X, LIMITE_Y_MIN, -0.5f }, b = {  LIMITE_X, LIMITE_Y_MIN, -0.5f };
        Vector3 c = {  LIMITE_X, LIMITE_Y_MAX, -0.5f }, d = { -LIMITE_X, LIMITE_Y_MAX, -0.5f };
        DrawLine3D(a, b, GREEN);  DrawLine3D(b, c, GREEN);
        DrawLine3D(c, d, GREEN);  DrawLine3D(d, a, GREEN);
    EndMode3D();

    if (con_hud) {
        // vida de la nave (izquierda)
        DrawText("Mike Montes", 20, 12, 20, RAYWHITE);
        DrawRectangle(20, 40, 220, 18, (Color){ 0, 60, 0, 255 });
        DrawRectangle(20, 40, 220 * jugador.vida / VIDA_JUGADOR, 18, GREEN);
        DrawRectangleLines(20, 40, 220, 18, RAYWHITE);

        // vida de la luna (centro)
        DrawText("Luna impostora", 300, 12, 20, RAYWHITE);
        DrawRectangle(300, 40, 300, 18, (Color){ 70, 0, 0, 255 });
        DrawRectangle(300, 40, 300 * vida_luna / VIDA_LUNA, 18, RED);
        DrawRectangleLines(300, 40, 300, 18, RAYWHITE);

        DrawText("WASD/flechas: mover | ESPACIO: disparar | P: pausa | M: malla | ESC: menu",
                 10, 870, 18, RAYWHITE);
    }
}