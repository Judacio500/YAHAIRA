#ifndef MOTOR_JUEGO_H
#define MOTOR_JUEGO_H
#include "yah.h"

typedef struct
{
	YAH_GAME *juego;
	double acumulado;
} MotorJuego;

/* la estructura se inicializa con {0} */
void motorAbrir(MotorJuego *motor,const char *ruta);
void motorCerrar(MotorJuego *motor);
void motorActivar(MotorJuego *motor,const char *entidad,int activo);
void motorMover(MotorJuego *motor,float vx,float vz,float delta,float *x,float *z);
#endif
