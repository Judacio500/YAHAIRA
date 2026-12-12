#include "cinematicas.h"

/* comienza una escena desde el primer fotograma */
void iniciarCinematica(Cinematica *cine,tipoCinematica tipo)
{
	cine->tipo = tipo;
	cine->tiempo = 0;
	ProgramaCine programa=PROGRAMA_VACIO;
	if(tipo==CINE_ALERTA) programa=PROGRAMA_ALERTA;
	else if(tipo==CINE_DERROTA) programa=PROGRAMA_DERROTA;
	else if(tipo==CINE_SALIDA) programa=PROGRAMA_HISTORIA;
	prepararCola(&cine->cola,programa);
}

/* actualiza el tiempo y avisa al main al terminar */
int actualizarCinematica(Cinematica *cine,float delta)
{
	if(cine->tipo == SIN_CINEMATICA) return 0;
	int termino=avanzarCola(&cine->cola,delta);
	cine->tiempo=(float)cine->cola.tiempoTotal;
	return termino;
}
