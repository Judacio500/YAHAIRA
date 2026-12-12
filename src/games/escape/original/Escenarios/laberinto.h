#ifndef LABERINTO_H
#define LABERINTO_H

#define MAX_FILAS 15
#define MAX_COLUMNAS 15
#define TAM_CELDA 3.0f

typedef enum
{
	PASILLO = 0,
	PARED = 1,
	ENTRADA = 2,
	SALIDA = 3,
	PREGUNTA = 4,
	INSCRIPCION = 5,
	PALANCAS = 6,
	ALTAR = 7,
	RELIQUIA = 8,
	INICIO_VILLANO = 9
} tipoCelda;

typedef struct
{
	int nivel, filas, columnas;
	int mapa[MAX_FILAS][MAX_COLUMNAS];
	int totalAcertijos;
	unsigned puertasResueltas;
	float jugadorX, jugadorZ;
	float villanoX, villanoZ;
	int objetivoFila, objetivoColumna;
	float tiempoGracia;
} Laberinto;


void cargarMapa(Laberinto *laberinto,int nivel);
void cerrarMotorLaberinto(void);
void cargarNivel(Laberinto *laberinto,int nivel);
float centroCelda(int indice);
int celdaActual(const Laberinto *laberinto,float x,float z);
int celdaLibre(const Laberinto *laberinto,int fila,int columna,int salidaAbierta);
void moverJugador(Laberinto *laberinto,float vx,float vz,float delta,int salidaAbierta);
void moverVillano(Laberinto *laberinto,float delta,int salidaAbierta);
int jugadorAlcanzado(const Laberinto *laberinto);
float tiempoHastaCaptura(const Laberinto *laberinto,int salidaAbierta);

#endif
