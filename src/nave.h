#ifndef NAVE_H
#define NAVE_H

#define NAVE_TOTAL 132

// Estos arreglos viven en nave_datos.c
extern const int nave_conexiones[][2];  extern const int nave_conexiones_n;
extern const int nave_tri_cabina[][3];  extern const int nave_tri_cabina_n;
extern const int nave_tri_oscuro[][3];  extern const int nave_tri_oscuro_n;
extern const int nave_tri_rojo[][3];    extern const int nave_tri_rojo_n;

int  nave_cargar(const char *ruta);
void nave_dibujar(int mostrar_malla);

#endif