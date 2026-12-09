#include "raylib.h"
#include "rlgl.h"
#include "nave.h"
#include "rostro.h"
#include"heroe.h"
#include "iluminacion.h"
#include "jugador.h"

/* El mundo: el suelo es el plano XY y la altura es Z.
   La nave avanza hacia +Y; la luna (villano) esta al fondo, en +Y, mirando hacia la nave. */
#define LUNA_ESCALA   4.0f
#define LUNA_Y       12.0f
#define LUNA_Z        2.0f

int main(void)
{
    InitWindow(1270, 1080, "Imposter Moon");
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
    Vector3 luna_pos = { 0.0f, LUNA_Y, LUNA_Z };
    Vector3 foco     = { -4.0f, 6.0f, 3.5f };          /* spotlight delante de la luna */

    int malla = 0;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        if (IsKeyPressed(KEY_M))     malla = !malla;
        if (IsKeyPressed(KEY_ONE))   rostro_set_expresion(EXP_NEUTRO);
        if (IsKeyPressed(KEY_TWO))   rostro_set_expresion(EXP_FELIZ);
        if (IsKeyPressed(KEY_THREE)) rostro_set_expresion(EXP_ENOJADO);
        if (IsKeyPressed(KEY_FOUR))  rostro_set_expresion(EXP_TRISTE);
        rostro_actualizar(dt);
        jugador_actualizar(&jugador, dt);

        iluminacion_camara(cam.position);
        iluminacion_spot(foco, luna_pos);              // el foco apunta al centro de la luna

        BeginDrawing();
            ClearBackground((Color){ 5, 5, 15, 255 });
            BeginMode3D(cam);
                iluminacion_empezar();                 // a partir de aqui se usa el shader 

                jugador_dibujar(&jugador, malla);      //Nave

                rlPushMatrix();                        //villano
                    rlTranslatef(luna_pos.x, luna_pos.y, luna_pos.z);
                    rlRotatef(90.0f, 1, 0, 0);         //su cara pasa de mirar +Z a mirar -Y
                    rlScalef(LUNA_ESCALA, LUNA_ESCALA, LUNA_ESCALA);
                    rostro_dibujar(malla);
                rlPopMatrix();

                iluminacion_terminar();                // fin del shader 

                // Referencias visuales
                rlPushMatrix();
                    rlTranslatef(0.0f, 0.0f, -0.5f);
                    rlRotatef(90.0f, 1, 0, 0);         /* DrawGrid dibuja en XZ; lo giramos al plano XY */
                    DrawGrid(30, 1.0f);
                rlPopMatrix();
                DrawSphere(foco, 0.2f, YELLOW);

                // Limites del mapa
                Vector3 a = { -LIMITE_X, LIMITE_Y_MIN, -0.5f }, b = {  LIMITE_X, LIMITE_Y_MIN, -0.5f };
                Vector3 c = {  LIMITE_X, LIMITE_Y_MAX, -0.5f }, d = { -LIMITE_X, LIMITE_Y_MAX, -0.5f };
                DrawLine3D(a, b, GREEN);  DrawLine3D(b, c, GREEN);
                DrawLine3D(c, d, GREEN);  DrawLine3D(d, a, GREEN);
            EndMode3D();

            DrawText("WASD/flechas: mover | 1-4: expresion | M: malla | ESC: salir", 10, 10, 20, RAYWHITE);
        EndDrawing();
    }
    iluminacion_liberar();
    CloseWindow();
    return 0;
}