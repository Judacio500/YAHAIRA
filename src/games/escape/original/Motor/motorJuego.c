#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "motorJuego.h"

/* un error del motor debe ser visible, no sustituimos la fisica silenciosamente */
static void comprobar(int error,const char *mensaje)
{
	if(error)
	{
		fprintf(stderr,"YAHAIRA: %s\n",mensaje);
		exit(EXIT_FAILURE);
	}
}

/* libera el mundo y reinicia el reloj */
void motorCerrar(MotorJuego *motor)
{
	if(motor->juego) yahCloseGame(motor->juego);
	motor->juego=NULL;
	motor->acumulado=0;
}

/* carga un mundo JSON sin crear una ventana grafica */
void motorAbrir(MotorJuego *motor,const char *ruta)
{
	motorCerrar(motor);
	motor->juego=yahOpenGame(ruta,60.0f);
	if(!motor->juego) fprintf(stderr,"No se pudo abrir %s\n",ruta);
	comprobar(!motor->juego,"No se pudo iniciar el mundo.");
	comprobar(!yahGameEntity(motor->juego,"jugador"),"Falta la entidad jugador.");
	fprintf(stderr,"YAHAIRA activo: %s (60 Hz)\n",ruta);
}

/* abrir una puerta desactiva su colisionador en el proximo paso */
void motorActivar(MotorJuego *motor,const char *entidad,int activo)
{
	comprobar(!motor->juego,"Mundo no inicializado.");
	comprobar(!yahGameEntity(motor->juego,entidad),"No existe el colisionador.");
	comprobar(yahGameSetInt(motor->juego,entidad,"enabled",activo),"No se pudo encolar el cambio de colision.");
}

/* envia velocidad, ejecuta pasos fijos y lee la posicion publicada por el motor */
void motorMover(MotorJuego *motor,float vx,float vz,float delta,float *x,float *z)
{
	const float paso=1.0f/60.0f;
	comprobar(!motor->juego,"Mundo no inicializado.");
	if(isfinite(delta) && delta>0) motor->acumulado+=fminf(delta,0.05f);
	while(motor->acumulado >= (double)paso)
	{
		comprobar(yahGameSetFloat(motor->juego,"jugador","vx",vx),"Error al enviar vx.");
		comprobar(yahGameSetFloat(motor->juego,"jugador","vz",vz),"Error al enviar vz.");
		comprobar(yahGameTick(motor->juego,paso),"Error de simulacion.");
		motor->acumulado-=paso;
	}
	YAH_DICT *jugador=yahGameEntity(motor->juego,"jugador");
	comprobar(!jugador,"El jugador no existe en el estado publicado.");
	*x=yahDictNumber(jugador,yahHashString("x"),NAN);
	*z=yahDictNumber(jugador,yahHashString("z"),NAN);
	comprobar(!isfinite(*x)||!isfinite(*z),"Posicion invalida.");
}
