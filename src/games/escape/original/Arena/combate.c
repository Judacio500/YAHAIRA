#include <math.h>
#include <stdlib.h>
#include "../Motor/motorJuego.h"
#include "arena.h"
#include "combate.h"

/* mundo fisico del jugador en la arena */
static MotorJuego motorArena={0};
static int cierreRegistrado=0;
void cerrarMotorArena(void)
{
	motorCerrar(&motorArena);
}


/* elimina todos los proyectiles de la lista y libera su memoria */
void liberarProyectiles(Combate *combate)
{
	while(combate->proyectiles != NULL)
	{
		Proyectil *aux = combate->proyectiles;
		combate->proyectiles = aux->siguiente;
		free(aux);
	}
}

/* establece las posiciones iniciales y reinicia la vida y los temporizadores */
/* la estructura debe inicializarse con {0} antes de llamar por primera vez */
void iniciarCombate(Combate *combate)
{
	liberarProyectiles(combate);
	combate->jugadorX = 15;
	combate->jugadorZ = 26;
	combate->angulo = 0;
	combate->villanoX = 15;
	combate->villanoY = 1.4f;
	combate->villanoZ = 5;
	combate->vidaJugador = VIDA_MAXIMA;
	combate->vidaVillano = VIDA_MAXIMA;
	combate->tiempo = 0;
	combate->tiempoDisparo = 0;
	combate->tiempoAtaque = INTERVALO_ESFERA;
	combate->tiempoContacto = 0;
	combate->estado = COMBATIENDO;
	if(!cierreRegistrado)
	{
		atexit(cerrarMotorArena);
		cierreRegistrado=1;
	}
	motorAbrir(&motorArena,"server/assets/Configuracion/arena.json");
}

/* mueve al jugador en x y z sin atravesar las paredes o columnas */
void moverJugadorArena(Combate *combate,float avance,float lateral,float delta)
{
	if(combate->estado != COMBATIENDO || delta <= 0)
	{
		return;
	}

	float longitud = hypotf(avance,lateral);
	if(longitud > 1)
	{
		avance /= longitud;
		lateral /= longitud;
	}

	float radianes = combate->angulo*PI/180.0f;
	float velocidad = 5.0f;
	float vx = (sinf(radianes)*avance+cosf(radianes)*lateral)*velocidad;
	float vz = (-cosf(radianes)*avance+sinf(radianes)*lateral)*velocidad;
	motorMover(&motorArena,vx,vz,delta,&combate->jugadorX,&combate->jugadorZ);
}

/* crea un proyectil y lo inserta al inicio de la lista enlazada */
/* Crea dinamicamente un proyectil que parte desde la
   posicion del jugador y sigue la direccion hacia la
   que esta mirando. Inserta el proyectil al inicio de
   una lista enlazada y establece un tiempo de espera
   de 0.25 segundos para controlar la frecuencia de disparo. */
int disparar(Combate *combate)
{
	if(combate->estado != COMBATIENDO || combate->tiempoDisparo > 0)
	{
		return 0;
	}

	Proyectil *nuevo = malloc(sizeof(*nuevo));
	if(nuevo == NULL)
	{
		return 0;
	}

	float radianes = combate->angulo*PI/180.0f;
	nuevo->direccionX = sinf(radianes);
	nuevo->direccionZ = -cosf(radianes);
	nuevo->direccionY = 0;
	nuevo->enemigo = 0;
	nuevo->x = combate->jugadorX;
	nuevo->y = ALTURA_OJOS;
	nuevo->z = combate->jugadorZ;
	nuevo->tiempo = 3.0f;
	nuevo->siguiente = combate->proyectiles;
	combate->proyectiles = nuevo;
	combate->tiempoDisparo = 0.25f;

	return 1;
}

/* mueve al villano hacia el jugador y hacia los lados sin atravesar columnas */
/* Controla el movimiento del villano calculando la
   direccion y distancia respecto al jugador. Utiliza
   un vector unitario para acercarse, un vector perpendicular
   para desplazarse lateralmente y una funcion seno para
   simular saltos. Comprueba las colisiones antes de
   actualizar su posicion para evitar atravesar obstaculos. */
static void moverVillanoArena(Combate *combate,float delta)
{
	float x = combate->jugadorX-combate->villanoX;
	float z = combate->jugadorZ-combate->villanoZ;
	float distancia = hypotf(x,z);
	float velocidad = 1.7f;

	/* salto simulado mediante una funcion seno */
	combate->villanoY = 1.4f+0.5f*fabsf(sinf(combate->tiempo*2.0f));

	if(distancia < 0.001f)
	{
		return;
	}

	/* el vector perpendicular permite avanzar hacia los lados */
	x /= distancia;
	z /= distancia;
	float avance = distancia > 3.2f ? fminf(velocidad*delta,distancia-3.2f) : 0;
	float lateral = sinf(combate->tiempo*1.25f)*1.6f*delta;
	float desplazamientoX = x*avance-z*lateral;
	float desplazamientoZ = z*avance+x*lateral;

	if(posicionLibreArena(combate->villanoX+desplazamientoX,combate->villanoZ,RADIO_VILLANO))
	{
		combate->villanoX += desplazamientoX;
	}
	if(posicionLibreArena(combate->villanoX,combate->villanoZ+desplazamientoZ,RADIO_VILLANO))
	{
		combate->villanoZ += desplazamientoZ;
	}
}

/* crea una esfera dirigida hacia la posicion actual del jugador */
/* Genera un proyectil enemigo desde la parte frontal
   del villano hacia la posicion actual del jugador.
   Calcula y normaliza el vector de direccion en los
   tres ejes, inserta el proyectil en la lista enlazada
   y reinicia el temporizador que controla la frecuencia
   de los ataques del villano. */
static void lanzarEsfera(Combate *combate)
{
	if(combate->tiempoAtaque > 0)
	{
		return;
	}

	float x = combate->jugadorX-combate->villanoX;
	float z = combate->jugadorZ-combate->villanoZ;
	float distancia = hypotf(x,z);
	if(distancia < 0.001f)
	{
		return;
	}

	Proyectil *nuevo = malloc(sizeof(*nuevo));
	if(nuevo == NULL)
	{
		return;
	}

	/* nace frente al rostro y apunta a la altura del jugador */
	nuevo->x = combate->villanoX+x/distancia*0.65f;
	nuevo->y = combate->villanoY-0.30f;
	nuevo->z = combate->villanoZ+z/distancia*0.65f;
	x = combate->jugadorX-nuevo->x;
	z = combate->jugadorZ-nuevo->z;
	float y = 1.2f-nuevo->y;
	float longitud = sqrtf(x*x+y*y+z*z);
	if(longitud < 0.001f)
	{
		free(nuevo);
		return;
	}
	nuevo->direccionX = x/longitud;
	nuevo->direccionY = y/longitud;
	nuevo->direccionZ = z/longitud;
	nuevo->enemigo = 1;
	nuevo->tiempo = 9.0f;
	nuevo->siguiente = combate->proyectiles;
	combate->proyectiles = nuevo;
	combate->tiempoAtaque = INTERVALO_ESFERA;
}

/* resta vida al jugador y comprueba si perdio el combate */
static void daniarJugador(Combate *combate)
{
	combate->vidaJugador -= DANIO_VILLANO;
	if(combate->vidaJugador <= 0)
	{
		combate->vidaJugador = 0;
		combate->estado = DERROTA;
	}
}

/* actualiza ambos tipos de proyectiles y elimina los que chocan o caducan */
/* Recorre la lista enlazada de proyectiles y actualiza
   sus posiciones de acuerdo con su direccion, velocidad
   y tiempo de vida. Divide el desplazamiento en pasos
   pequenos para mejorar la deteccion de colisiones.
   Comprueba los impactos contra obstaculos y personajes,
   aplica el danio correspondiente y elimina los proyectiles
   que chocan o caducan. Tambien verifica si el combate
   termina en victoria o derrota. */
static void actualizarProyectiles(Combate *combate,float delta)
{
	Proyectil **aux = &combate->proyectiles;

	while(*aux != NULL)
	{
		Proyectil *actual = *aux;
		int eliminar = 0;
		float velocidad = actual->enemigo ? 4.0f : 18.0f;
		float radio = actual->enemigo ? RADIO_ESFERA : 0.08f;
		float recorrido = velocidad*fminf(delta,actual->tiempo);
		int pasos = (int)ceilf(recorrido/0.15f);
		if(pasos < 1)
		{
			pasos = 1;
		}
		float paso = recorrido/pasos;

		for(int i = 0; i < pasos && !eliminar; i++)
		{
			actual->x += actual->direccionX*paso;
			actual->y += actual->direccionY*paso;
			actual->z += actual->direccionZ*paso;

			if(!posicionLibreArena(actual->x,actual->z,radio))
			{
				eliminar = 1;
			}
			else if(actual->enemigo)
			{
				float x = actual->x-combate->jugadorX;
				float z = actual->z-combate->jugadorZ;
				float distancia = RADIO_JUGADOR+radio;
				if(x*x+z*z <= distancia*distancia && actual->y+radio >= 0 && actual->y-radio <= ALTURA_OJOS+0.15f)
				{
					daniarJugador(combate);
					eliminar = 1;
				}
			}
			else
			{
				float x = actual->x-combate->villanoX;
				float y = actual->y-combate->villanoY;
				float z = actual->z-combate->villanoZ;
				float distancia = RADIO_VILLANO+radio;
				if(x*x+y*y+z*z <= distancia*distancia)
				{
					combate->vidaVillano -= DANIO_DISPARO;
					eliminar = 1;
					if(combate->vidaVillano <= 0)
					{
						combate->vidaVillano = 0;
						combate->estado = VICTORIA;
					}
				}
			}

			if(combate->estado != COMBATIENDO)
			{
				liberarProyectiles(combate);
				return;
			}
		}

		actual->tiempo -= delta;
		if(eliminar || actual->tiempo <= 0)
		{
			*aux = actual->siguiente;
			free(actual);
		}
		else
		{
			aux = &actual->siguiente;
		}
	}
}

/* comprueba el contacto con el villano sin compartir el tiempo de las esferas */
static void ataqueVillano(Combate *combate)
{
	float distancia = hypotf(combate->jugadorX-combate->villanoX,combate->jugadorZ-combate->villanoZ);
	if(distancia <= 1.55f && combate->tiempoContacto <= 0)
	{
		daniarJugador(combate);
		combate->tiempoContacto = 1.5f;
		if(combate->estado == DERROTA)
		{
			liberarProyectiles(combate);
		}
	}
}

/* actualiza el movimiento, los tiempos, los disparos y las condiciones de estado */
void actualizarCombate(Combate *combate,float delta)
{
	if(combate->estado != COMBATIENDO || delta <= 0)
	{
		return;
	}
	/* limita el salto temporal si se detiene la ventana */
	delta = fminf(delta,0.05f);
	combate->tiempo += delta;
	combate->tiempoDisparo = fmaxf(0,combate->tiempoDisparo-delta);
	combate->tiempoAtaque = fmaxf(0,combate->tiempoAtaque-delta);
	combate->tiempoContacto = fmaxf(0,combate->tiempoContacto-delta);

	moverVillanoArena(combate,delta);
	lanzarEsfera(combate);
	actualizarProyectiles(combate,delta);
	if(combate->estado == COMBATIENDO)
	{
		ataqueVillano(combate);
	}
}
