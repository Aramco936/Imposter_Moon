#include "raylib.h"
#include "rlgl.h"
#include "nave.h"
#include "rostro.h"
#include "heroe.h"
#include "iluminacion.h"

int main(void)
{
    InitWindow(900, 900, "Imposter Moon");
    SetTargetFPS(60);

    if (!nave_cargar("assets/vertices_nave.txt")) return 1;
    if (!rostro_cargar("assets/verticesz.txt", "assets/texturaluna.png")) return 1;
    if (!heroe_cargar("assets/heroe.txt", "assets/texturaheroe.png")) return 1;
    if (!iluminacion_cargar()) return 1;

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
        if (IsKeyPressed(KEY_TAB)) { modo = (modo + 1) % 3; rot_x = 0.0f; rot_y = 0.0f; }
        if (IsKeyPressed(KEY_ONE))   rostro_set_expresion(EXP_NEUTRO);
        if (IsKeyPressed(KEY_TWO))   rostro_set_expresion(EXP_FELIZ);
        if (IsKeyPressed(KEY_THREE)) rostro_set_expresion(EXP_ENOJADO);
        if (IsKeyPressed(KEY_FOUR))  rostro_set_expresion(EXP_TRISTE);
        rostro_actualizar(dt);

        Camera3D cam = (modo == 0) ? cam_nave : cam_rostro;
        iluminacion_camara(cam.position);

        Vector3 foco = (modo == 0) ? (Vector3){ -3.0f, -4.0f, 6.0f } : (Vector3){ -2.5f,  3.5f, 6.0f };  /*foco sobre la nave y foco sobre el rostro */
        iluminacion_spot(foco, (Vector3){ 0.0f, 0.0f, 0.0f });

        BeginDrawing();
            ClearBackground((Color){ 5, 5, 15, 255 });
            BeginMode3D(cam);
                iluminacion_empezar();               // a partir de aqui se usa el shader
                rlPushMatrix();
                    rlRotatef(rot_x, 1, 0, 0);
                    rlRotatef(rot_y, 0, 1, 0);
                    if (modo == 0) {
                        rlScalef(2.0f, 2.0f, 2.0f);
                        nave_dibujar(malla);
                    } else if (modo == 1){
                        rlScalef(5.0f, 5.0f, 5.0f);
                        rostro_dibujar(malla);
                    }else {
                        rlScalef(4.0f, 4.0f, 4.0f);
                        heroe_dibujar(malla);
                    }
                rlPopMatrix();
                iluminacion_terminar();              //aqui se deja de usar
                DrawSphere(foco, 0.2f, YELLOW);     // solo para ver donde esta el foco
            EndMode3D();

            DrawText("TAB nave/rostro/Heroe|Flechas: rotar | M: malla | ESC: salir", 10, 10, 20, RAYWHITE);
            if (modo == 1) {
                const char *nombres[] = { "Neutro", "Feliz", "Enojado", "Triste" };
                DrawText(TextFormat("Expresion: %s  (teclas 1-4)", nombres[rostro_expresion()]), 10, 40, 20, YELLOW);
            }
        EndDrawing();
    }
    iluminacion_liberar();
    CloseWindow();
    return 0;
}