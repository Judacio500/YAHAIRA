#ifndef CAMARA_JUGADOR_H
#define CAMARA_JUGADOR_H
#include "laberinto.h"

#define ESCALA_ARQUEOLOGO 0.57f

typedef struct
{
	float x,y,z;
	float objetivoX,objetivoY,objetivoZ;
	float distancia;
} CamaraJugador;

CamaraJugador calcularCamaraJugador(const Laberinto *laberinto,float angulo,int salidaAbierta);

#endif
