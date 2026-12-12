#ifndef CINEMATICAS_H
#define CINEMATICAS_H
#include "../Estructuras/colaCinematicas.h"

typedef enum
{
	SIN_CINEMATICA,
	CINE_ALERTA,
	CINE_DERROTA,
	CINE_SALIDA
} tipoCinematica;

typedef struct
{
	tipoCinematica tipo;
	float tiempo;
	ColaCinematicas cola;
} Cinematica;

/* inicia y actualiza una escena sin crear otra ventana */
void iniciarCinematica(Cinematica *cine,tipoCinematica tipo);
int actualizarCinematica(Cinematica *cine,float delta);

/* dibuja el pasillo, el rostro, la camara y los subtitulos */
void dibujarCinematica(const Cinematica *cine,int ancho,int alto,unsigned int textura,int rostroCargado);
void dibujarPausaCine(int ancho,int alto);
void dibujarGameOver(int ancho,int alto,int porTiempo);

#endif
