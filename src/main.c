#include "raylib.h"
#include "rlgl.h"
#include "nave.h"
#include "rostro.h"

int main(void)
{
    InitWindow(900, 900, "Imposter Moon");
    SetTargetFPS(60);

    if (!nave_cargar("assets/vertices_nave.txt")) return 1;
    if (!rostro_cargar("assets/verticesz.txt", "assets/texturavillano.png")) return 1;

    // Camara 1 nave
    Camera3D cam_nave = { 0 };
    cam_nave.position   = (Vector3){ 0.0f, -8.16f, 3.80f };
    cam_nave.target     = (Vector3){ 0.0f, 0.0f, 0.0f };
    cam_nave.up         = (Vector3){ 0.0f, 0.0f, 1.0f };
    cam_nave.fovy       = 45.0f;
    cam_nave.projection = CAMERA_PERSPECTIVE;

    // Camara 2 rostro
    Camera3D cam_rostro = { 0 };
    cam_rostro.position   = (Vector3){ 0.0f, 0.0f, 9.0f };
    cam_rostro.target     = (Vector3){ 0.0f, 0.0f, 0.0f };
    cam_rostro.up         = (Vector3){ 0.0f, 1.0f, 0.0f };
    cam_rostro.fovy       = 45.0f;
    cam_rostro.projection = CAMERA_PERSPECTIVE;

    float rot_x = 0.0f, rot_y = 0.0f;
    int malla = 1;
    int modo = 0;                               /* 0 = nave, 1 = rostro */

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        if (IsKeyDown(KEY_LEFT))  rot_y -= 90.0f * dt;
        if (IsKeyDown(KEY_RIGHT)) rot_y += 90.0f * dt;
        if (IsKeyDown(KEY_UP))    rot_x -= 90.0f * dt;
        if (IsKeyDown(KEY_DOWN))  rot_x += 90.0f * dt;
        if (IsKeyPressed(KEY_M))  malla = !malla;
        if (IsKeyPressed(KEY_TAB)) { modo = !modo; rot_x = 0.0f; rot_y = 0.0f; }

        BeginDrawing();
            ClearBackground((Color){ 5, 5, 15, 255 });
            BeginMode3D(modo == 0 ? cam_nave : cam_rostro);
                rlPushMatrix();
                    rlRotatef(rot_x, 1, 0, 0);
                    rlRotatef(rot_y, 0, 1, 0);
                    if (modo == 0) {
                        rlScalef(2.0f, 2.0f, 2.0f);
                        nave_dibujar(malla);
                    } else {
                        rlScalef(5.0f, 5.0f, 5.0f);
                        rostro_dibujar(malla);
                    }
                rlPopMatrix();
            EndMode3D();
            DrawText("TAB nave/rostro | Flechas: rotar | M: malla | ESC: salir", 10, 10, 20, RAYWHITE);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}