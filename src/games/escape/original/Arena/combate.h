#ifndef COMBATE_H
#define COMBATE_H

#define VIDA_MAXIMA 100
#define DANIO_DISPARO 20
#define DANIO_VILLANO 10
#define ALTURA_OJOS 1.6f
#define RADIO_JUGADOR 0.3f
#define RADIO_VILLANO 0.9f
#define PI 3.14159265f
#define RADIO_ESFERA 0.30f
#define INTERVALO_ESFERA 3.0f

/* estados del combate */
typedef enum
{
	COMBATIENDO,
	VICTORIA,
	DERROTA
} estadoCombate;

/* datos de un proyectil de la lista enlazada */
typedef struct Proyectil
{
	float x,y,z;
	float direccionX,direccionY,direccionZ;
	int enemigo;
	float tiempo;
	struct Proyectil *siguiente;
} Proyectil;

/* posiciones, vida y tiempos del combate */
typedef struct
{
	float jugadorX,jugadorZ,angulo;
	float villanoX,villanoY,villanoZ;
	int vidaJugador,vidaVillano;
	float tiempo,tiempoDisparo,tiempoAtaque,tiempoContacto;
	estadoCombate estado;
	Proyectil *proyectiles;
} Combate;

/* funciones del combate */
void cerrarMotorArena(void);
void iniciarCombate(Combate *combate);
void liberarProyectiles(Combate *combate);
void moverJugadorArena(Combate *combate,float avance,float lateral,float delta);
int disparar(Combate *combate);
void actualizarCombate(Combate *combate,float delta);

#endif
