#ifndef ROSTRO_H
#define ROSTRO_H

#define ROSTRO_TOTAL 140
#define EXP_NEUTRO  0
#define EXP_FELIZ   1
#define EXP_ENOJADO 2
#define EXP_TRISTE  3

/* Estos arreglos viven en rostro_datos.c */
extern const int rostro_conexiones[][2]; 
extern const int rostro_conexiones_n;

extern const int rostro_tri_piel[][3];   
extern const int rostro_tri_piel_n;

extern const int rostro_tri_ojos[][3];   
extern const int rostro_tri_ojos_n;

extern const int rostro_tri_cejas[][3];  
extern const int rostro_tri_cejas_n;

extern const int rostro_tri_boca[][3];   
extern const int rostro_tri_boca_n;

/* Llamar DESPUES de InitWindow (la textura necesita la ventana) */
int  rostro_cargar(const char *ruta_vertices, const char *ruta_textura);
void rostro_dibujar(int mostrar_malla);
//expresiones
void rostro_objetivo_expresion(int estado, float p[][3]);  /* vive en rostro_expresiones.c */
void rostro_set_expresion(int e);    /* inicia la transicion hacia la expresion e */
void rostro_actualizar(float dt);    /* avanza la transicion (llamar cada cuadro) */
int  rostro_expresion(void);         /* devuelve la expresion actual */
void rostro_alternar_caras(void);   /* alterna la iluminacion de dos caras */
int  rostro_dos_caras(void);

#endif