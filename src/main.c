#include "raylib.h"
#include "rlgl.h"
#include "nave.h"
#include "rostro.h"
#include "iluminacion.h"
#include "jugador.h"
#include "proyectiles.h"

/* El mundo: el suelo es el plano XY y la altura es Z.
La nave avanza hacia +Y; la luna (villano) esta al fondo, en +Y, mirando hacia la nave. */
#define LUNA_ESCALA   4.0f
#define LUNA_Y       12.0f
#define LUNA_Z        1.0f
#define LUNA_RADIO    1.7f      //radio de colision
#define VIDA_LUNA   100
#define DANO_DISPARO  4

int main(void)
{
    InitWindow(900, 900, "Imposter Moon");
    SetTargetFPS(60);

    if (!nave_cargar("assets/vertices_nave.txt")) return 1;
    if (!rostro_cargar("assets/verticesz.txt", "assets/texturavillano.png")) return 1;
    if (!iluminacion_cargar()) return 1;

    /* Camara de tercera persona: detras y arriba de la nave, mirando hacia la luna */
    Camera3D cam = { 0 };
    cam.position   = (Vector3){ 0.0f, -9.0f, 4.5f };
    cam.target     = (Vector3){ 0.0f,  3.0f, 1.5f };
    cam.up         = (Vector3){ 0.0f,  0.0f, 1.0f };   /* la altura es Z */
    cam.fovy       = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    Jugador jugador;
    jugador_iniciar(&jugador);
    ListaProy disparos = { 0 };                        /* lista de proyectiles, vacia */
    Vector3 luna_pos = { 0.0f, LUNA_Y, LUNA_Z };
    Vector3 foco     = { -4.0f, 6.0f, 3.5f };          /* spotlight delante de la luna */
    int vida_luna = VIDA_LUNA;
    int categoria_prev = -1;                           /* para cambiar la expresion solo al cruzar un umbral */

    int malla = 0;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        if (IsKeyPressed(KEY_M))     malla = !malla;
        if (IsKeyPressed(KEY_ONE))   rostro_set_expresion(EXP_NEUTRO);
        if (IsKeyPressed(KEY_TWO))   rostro_set_expresion(EXP_FELIZ);
        if (IsKeyPressed(KEY_THREE)) rostro_set_expresion(EXP_ENOJADO);
        if (IsKeyPressed(KEY_FOUR))  rostro_set_expresion(EXP_TRISTE);
        if (IsKeyPressed(KEY_R)) {                     /* reiniciar el combate */
            vida_luna = VIDA_LUNA;
            proy_vaciar(&disparos);
            jugador_iniciar(&jugador);
            categoria_prev = -1;
        }

        /* --- logica del juego --- */
        jugador_actualizar(&jugador, dt);
        if (vida_luna > 0) jugador_disparar(&jugador, &disparos, dt);
        proy_actualizar(&disparos, dt);

        int golpes = proy_colision_circulo(&disparos, luna_pos.x, luna_pos.y, LUNA_RADIO);
        vida_luna -= golpes * DANO_DISPARO;
        if (vida_luna < 0) vida_luna = 0;

        //La expresion de la luna depende de su vida: neutra, enojada y triste
        int pct = vida_luna * 100 / VIDA_LUNA;
        int categoria = (pct > 60) ? EXP_NEUTRO : (pct > 25) ? EXP_ENOJADO : EXP_TRISTE;
        if (categoria != categoria_prev) { rostro_set_expresion(categoria); categoria_prev = categoria; }
        rostro_actualizar(dt);

        iluminacion_camara(cam.position);
        iluminacion_spot(foco, luna_pos);              // el foco apunta al centro de la luna 

        BeginDrawing();
            ClearBackground((Color){ 5, 5, 15, 255 });
            BeginMode3D(cam);
                iluminacion_empezar();                 // a partir de aqui se usa el shader

                jugador_dibujar(&jugador, malla);      //la nave

                rlPushMatrix();                        //la luna impostora
                    rlTranslatef(luna_pos.x, luna_pos.y, luna_pos.z);
                    rlRotatef(90.0f, 1, 0, 0);         // su cara pasa de mirar +Z a mirar -Y 
                    rlScalef(LUNA_ESCALA, LUNA_ESCALA, LUNA_ESCALA);
                    rostro_dibujar(malla);
                rlPopMatrix();

                iluminacion_terminar();                // aqui se deja de usar el shader 

                proy_dibujar(&disparos);               // disparos (sin shader: color plano)

                // Referencias visuales
                rlPushMatrix();
                    rlTranslatef(0.0f, 0.0f, -0.5f);
                    rlRotatef(90.0f, 1, 0, 0);         // DrawGrid
                    DrawGrid(30, 1.0f);
                rlPopMatrix();
                DrawSphere(foco, 0.2f, YELLOW);

                Vector3 a = { -LIMITE_X, LIMITE_Y_MIN, -0.5f }, b = {  LIMITE_X, LIMITE_Y_MIN, -0.5f };
                Vector3 c = {  LIMITE_X, LIMITE_Y_MAX, -0.5f }, d = { -LIMITE_X, LIMITE_Y_MAX, -0.5f };
                DrawLine3D(a, b, GREEN);  DrawLine3D(b, c, GREEN);
                DrawLine3D(c, d, GREEN);  DrawLine3D(d, a, GREEN);
            EndMode3D();

            /* HUD */
            DrawText("Luna impostora", 300, 12, 20, RAYWHITE);
            DrawRectangle(300, 40, 300, 18, (Color){ 70, 0, 0, 255 });
            DrawRectangle(300, 40, 300 * vida_luna / VIDA_LUNA, 18, RED);
            DrawRectangleLines(300, 40, 300, 18, RAYWHITE);
            if (vida_luna == 0) DrawText("LA LUNA CAYO!  (R: reiniciar)", 270, 70, 24, YELLOW);

            DrawText("WASD/flechas: mover | ESPACIO: disparar | 1-4: expresion | M: malla | R: reiniciar",
                     10, 870, 18, RAYWHITE);
        EndDrawing();
    }
    proy_vaciar(&disparos);
    iluminacion_liberar();
    CloseWindow();
    return 0;
}