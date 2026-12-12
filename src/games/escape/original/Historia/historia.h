#ifndef HISTORIA_H
#define HISTORIA_H
#include "../Estructuras/colaCinematicas.h"
#define DURACION_HISTORIA 120.0f
#define DURACION_VICTORIA 14.0f


int iniciarHistoria(void);
void liberarHistoria(void);
void dibujarDiamante(float x,float y,float z,float tiempo,float escala);
void dibujarHistoria(TramoCine tramo,float tiempo,int ancho,int alto);
void dibujarVictoria(float tiempo,int ancho,int alto);
#endif
