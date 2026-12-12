#include <math.h>
#include "colaCinematicas.h"

/* reinicia una cola circular de escenas pendientes */
void iniciarCola(ColaCinematicas *cola)
{
	cola->frente=cola->final=cola->cantidad=0;
	cola->tiempoTramo=cola->tiempoTotal=0;
}

/* inserta una escena al final de la cola */
int encolarEscena(ColaCinematicas *cola,TramoCine tipo,float duracion)
{
	if(cola->cantidad>=CAPACIDAD_COLA || tipo==TRAMO_NINGUNO || !isfinite(duracion) || duracion<=0) return 0;
	cola->datos[cola->final]=(EscenaPendiente){tipo,duracion};
	cola->final=(cola->final+1)%CAPACIDAD_COLA;
	cola->cantidad++;
	return 1;
}

/* retira la primera escena: FIFO */
int desencolarEscena(ColaCinematicas *cola)
{
	if(!cola->cantidad) return 0;
	cola->frente=(cola->frente+1)%CAPACIDAD_COLA;
	cola->cantidad--;
	cola->tiempoTramo=0;
	return 1;
}

/* consulta la primera escena sin retirarla */
TramoCine escenaActual(const ColaCinematicas *cola)
{
	return cola->cantidad ? cola->datos[cola->frente].tipo : TRAMO_NINGUNO;
}

/* organiza las escenas con las duraciones originales del juego */
void prepararCola(ColaCinematicas *cola,ProgramaCine programa)
{
	iniciarCola(cola);
	if(programa==PROGRAMA_ALERTA) encolarEscena(cola,TRAMO_ALERTA,8);
	else if(programa==PROGRAMA_DERROTA) encolarEscena(cola,TRAMO_DERROTA,4);
	else if(programa==PROGRAMA_VICTORIA) encolarEscena(cola,TRAMO_VICTORIA,14);
	else if(programa==PROGRAMA_HISTORIA)
	{
		encolarEscena(cola,TRAMO_DERRUMBE,12);
		encolarEscena(cola,TRAMO_ARQUEOLOGO,14);
		encolarEscena(cola,TRAMO_ALTAR,12);
		encolarEscena(cola,TRAMO_DESCENSO,17);
		encolarEscena(cola,TRAMO_AYUDA,17);
		encolarEscena(cola,TRAMO_TRAICION,18);
		encolarEscena(cola,TRAMO_TRANSFORMACION,17);
		encolarEscena(cola,TRAMO_PRESENTE,13);
	}
}

/* avanza el reloj y retira escenas terminadas sin perder tiempo sobrante */
int avanzarCola(ColaCinematicas *cola,float delta)
{
	if(!isfinite(delta) || delta<0) return cola->cantidad==0;
	double pendiente=delta;
	while(cola->cantidad && pendiente>0)
	{
		double restante=cola->datos[cola->frente].duracion-cola->tiempoTramo;
		if(pendiente>=restante)
		{
			cola->tiempoTotal+=restante;
			pendiente-=restante;
			desencolarEscena(cola);
		}
		else
		{
			cola->tiempoTramo+=pendiente;
			cola->tiempoTotal+=pendiente;
			pendiente=0;
		}
	}
	return cola->cantidad==0;
}
