#include <math.h>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "iluminacion.h"

static Shader sh;
static int loc_viewPos;
static int loc_dosCaras;
static int loc_spotPos;
static int loc_spotDir;

// Ubicaciones de los uniforms de material 
static int loc_matDifuso;
static int loc_matEspecular;
static int loc_matBrillo;
static int loc_matAmbiental;
static int loc_matEmisivo;

int iluminacion_cargar(void)
{
    sh = LoadShader("assets/shaders/luz.vs", "assets/shaders/luz.fs");
    if (sh.id == 0 || sh.id == rlGetShaderIdDefault()) {
        TraceLog(LOG_ERROR, "No se pudo cargar el shader de iluminacion");
        return 0;
    }
    loc_viewPos  = GetShaderLocation(sh, "viewPos");
    loc_dosCaras = GetShaderLocation(sh, "dosCaras");
    loc_spotPos  = GetShaderLocation(sh, "spotPos");
    loc_spotDir  = GetShaderLocation(sh, "spotDir");

    loc_matDifuso    = GetShaderLocation(sh, "matDifuso");
    loc_matEspecular = GetShaderLocation(sh, "matEspecular");
    loc_matBrillo    = GetShaderLocation(sh, "matBrillo");
    loc_matAmbiental = GetShaderLocation(sh, "matAmbiental");
    loc_matEmisivo = GetShaderLocation(sh, "matEmisivo");

    // Luz global. Mas tenue que antes para que el spotlight se note 
    Vector3 luzDir   = Vector3Normalize((Vector3){ 0.3f, -0.3f, -1.0f });
    Vector3 luzColor = { 0.45f, 0.47f, 0.55f };
    Vector3 ambiente = { 0.20f, 0.22f, 0.30f };
    SetShaderValue(sh, GetShaderLocation(sh, "luzDir"),   &luzDir,   SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, GetShaderLocation(sh, "luzColor"), &luzColor, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, GetShaderLocation(sh, "ambiente"), &ambiente, SHADER_UNIFORM_VEC3);

    /* Luz spotlight. Color y cono son fijos; posicion y direccion las manda iluminacion_spot */
    Vector3 spotColor = { 1.0f, 0.70f, 1.0f };               //morado claro 
    float interior = cosf(12.0f * DEG2RAD);                  // luz completa hasta 12 grados 
    float exterior = cosf(22.0f * DEG2RAD);                  //se apaga del todo a los 22 
    SetShaderValue(sh, GetShaderLocation(sh, "spotColor"),    &spotColor, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, GetShaderLocation(sh, "spotInterior"), &interior,  SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, GetShaderLocation(sh, "spotExterior"), &exterior,  SHADER_UNIFORM_FLOAT);

    // Material por defecto para no arrancar en ceros
    float def_emisivo = 0.0f;
    float def_amb = 1.0f, def_dif = 1.0f, def_esp = 0.3f, def_brillo = 32.0f;
    SetShaderValue(sh, loc_matAmbiental, &def_amb, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, loc_matDifuso,    &def_dif,    SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, loc_matEspecular, &def_esp,    SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, loc_matBrillo,    &def_brillo, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, loc_matEmisivo, &def_emisivo, SHADER_UNIFORM_FLOAT);

    iluminacion_spot((Vector3){ -2.5f, 3.5f, 6.0f }, (Vector3){ 0.0f, 0.0f, 0.0f });
    return 1;
}

void iluminacion_camara(Vector3 pos) { SetShaderValue(sh, loc_viewPos, &pos, SHADER_UNIFORM_VEC3); }

void iluminacion_spot(Vector3 posicion, Vector3 objetivo)
{
    Vector3 dir = Vector3Normalize(Vector3Subtract(objetivo, posicion));   // eje del cono 
    SetShaderValue(sh, loc_spotPos, &posicion, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh, loc_spotDir, &dir,      SHADER_UNIFORM_VEC3);
}

void iluminacion_empezar(void)  { BeginShaderMode(sh); }
void iluminacion_terminar(void) { EndShaderMode(); }
void iluminacion_liberar(void)  { UnloadShader(sh); }

void iluminacion_dos_caras(int activo)
{
    rlDrawRenderBatchActive();   /* dibuja primero lo pendiente con el valor anterior */
    SetShaderValue(sh, loc_dosCaras, &activo, SHADER_UNIFORM_INT);
}

// Vacia el lote actual antes de cambiar de material para no mezclar piezas 
void iluminacion_material(float ambiental, float difuso, float especular, float brillo)
{
    rlDrawRenderBatchActive();
    SetShaderValue(sh, loc_matAmbiental, &ambiental, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, loc_matDifuso,    &difuso,    SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, loc_matEspecular, &especular, SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh, loc_matBrillo,    &brillo,    SHADER_UNIFORM_FLOAT);
}

// Vacia el lote actual antes de cambiar la emision para no iluminar otras piezas
void iluminacion_emisivo(float emisivo)
{
    rlDrawRenderBatchActive();
    SetShaderValue(sh, loc_matEmisivo, &emisivo, SHADER_UNIFORM_FLOAT);
}