#ifndef ILUMINACION_H
#define ILUMINACION_H
#include "raylib.h"

int  iluminacion_cargar(void);              /* llamar DESPUES de InitWindow */
void iluminacion_camara(Vector3 pos);       /* cada cuadro: donde esta la camara */
void iluminacion_empezar(void);             /* lo que se dibuje despues usa el shader */
void iluminacion_terminar(void);
void iluminacion_liberar(void);
void iluminacion_dos_caras(int activo);
void iluminacion_spot(Vector3 posicion, Vector3 objetivo);  /* donde esta el foco y a donde apunta */
void iluminacion_material(float ambiental, float difuso, float especular, float brillo);/*cambia el material activo */
void iluminacion_emisivo(float emisivo); // activa o apaga el brillo propio (0.0 = normal)

#endif