#ifndef HEROE_H
#define HEROE_H

#define HEROE_TOTAL 174

extern const int heroe_conexiones[][2];
extern const int heroe_conexiones_n;

extern const int heroe_tri_piel[][3];
extern const int heroe_tri_piel_n;

extern const int heroe_tri_barba[][3];
extern const int heroe_tri_barba_n;

extern const int heroe_tri_pelo[][3];
extern const int heroe_tri_pelo_n;

extern const int heroe_tri_cejas[][3];
extern const int heroe_tri_cejas_n;

extern const int heroe_tri_ojos[][3];
extern const int heroe_tri_ojos_n;

extern const int heroe_tri_pupilas[][3];
extern const int heroe_tri_pupilas_n;

extern const int heroe_tri_boca[][3];
extern const int heroe_tri_boca_n;

extern const int heroe_tri_camisa[][3];
extern const int heroe_tri_camisa_n;

extern const int heroe_tri_manos[][3];
extern const int heroe_tri_manos_n;

extern const int heroe_tri_pantalon[][3];
extern const int heroe_tri_pantalon_n;

int  heroe_cargar(const char *ruta_vertices, const char *ruta_textura);
void heroe_dibujar(int mostrar_malla);
void heroe_liberar(void);

#endif