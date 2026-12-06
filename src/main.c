#include "raylib.h"
#include "rlgl.h"
#include "nave.h"

int main(void)
{
    InitWindow(900, 900, "Imposter Moon");
    SetTargetFPS(60);

    if (!nave_cargar("assets/vertices_nave.txt")) return 1;

    Camera3D cam = { 0 };
    cam.position   = (Vector3){ 0.0f, -8.16f, 3.80f };
    cam.target     = (Vector3){ 0.0f, 0.0f, 0.0f };
    cam.up         = (Vector3){ 0.0f, 0.0f, 1.0f };
    cam.fovy       = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    float rot_x = -0.0f, rot_y = 0.0f;
    int malla = 1;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        if (IsKeyDown(KEY_LEFT))  rot_y -= 90.0f * dt;
        if (IsKeyDown(KEY_RIGHT)) rot_y += 90.0f * dt;
        if (IsKeyDown(KEY_UP))    rot_x -= 90.0f * dt;
        if (IsKeyDown(KEY_DOWN))  rot_x += 90.0f * dt;
        if (IsKeyPressed(KEY_M))  malla = !malla;

        BeginDrawing();
            ClearBackground((Color){ 5, 5, 15, 255 });
            BeginMode3D(cam);
                rlPushMatrix();
                    rlRotatef(rot_x, 1, 0, 0);
                    rlRotatef(rot_y, 0, 1, 0);
                    rlScalef(2.0f, 2.0f, 2.0f);
                    nave_dibujar(malla);
                rlPopMatrix();
            EndMode3D();
            DrawText("Flechas: rotar | M: malla | ESC: salir", 10, 10, 20, RAYWHITE);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}