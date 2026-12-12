#ifndef COLA_CINEMATICAS_H
#define COLA_CINEMATICAS_H

#define CAPACIDAD_COLA 16

typedef enum
{
	TRAMO_NINGUNO, TRAMO_ALERTA, TRAMO_DERROTA, TRAMO_DERRUMBE,
	TRAMO_ARQUEOLOGO, TRAMO_ALTAR, TRAMO_DESCENSO, TRAMO_AYUDA,
	TRAMO_TRAICION, TRAMO_TRANSFORMACION, TRAMO_PRESENTE,
	TRAMO_VICTORIA
} TramoCine;

typedef enum
{
	PROGRAMA_VACIO, PROGRAMA_ALERTA, PROGRAMA_DERROTA,
	PROGRAMA_HISTORIA, PROGRAMA_VICTORIA
} ProgramaCine;

typedef struct
{
	TramoCine tipo;
	float duracion;
} EscenaPendiente;

typedef struct
{
	EscenaPendiente datos[CAPACIDAD_COLA];
	int frente,final,cantidad;
	double tiempoTramo,tiempoTotal;
} ColaCinematicas;

void iniciarCola(ColaCinematicas *cola);
int encolarEscena(ColaCinematicas *cola,TramoCine tipo,float duracion);
int desencolarEscena(ColaCinematicas *cola);
TramoCine escenaActual(const ColaCinematicas *cola);
void prepararCola(ColaCinematicas *cola,ProgramaCine programa);
int avanzarCola(ColaCinematicas *cola,float delta);
#endif
