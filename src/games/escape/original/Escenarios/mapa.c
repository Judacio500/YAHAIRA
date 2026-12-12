#include <math.h>
#include <string.h>
#include "laberinto.h"

/* nivel 0 de la demostracion */
static const char *nivel0[] = {
	"11111111111",
	"19020040001",
	"11111111101",
	"10000000501",
	"10111111111",
	"10003111111",
	"11111111111"
};

/* nivel 1 */
static const char *nivel1[] = {
	"111111111111111",
	"192000004000001",
	"111111111111101",
	"100000500008001",
	"101111111111111",
	"100800000000001",
	"111111111111101",
	"100000000600001",
	"101111111111111",
	"100000000008001",
	"111111111111101",
	"100007000000001",
	"101111111111111",
	"100000000000031",
	"111111111111111"
};

/* calcular la coordenada del centro de una celda del mapa */
float centroCelda(int indice)
{
	return (indice + 0.5f) * TAM_CELDA;
}

/* cargar la matriz del nivel y ver las posiciones iniciales del jugador y del villano */
void cargarMapa(Laberinto *laberinto, int nivel)
{
	const char **mapa = nivel == 0 ? nivel0 : nivel1;
	memset(laberinto, 0, sizeof(*laberinto)); /* escribe el mismo valor byte por byte en un espacio de memoria */
	laberinto->nivel = nivel == 0 ? 0 : 1;
	laberinto->filas = nivel == 0 ? 7 : 15;
	laberinto->columnas = nivel == 0 ? 11 : 15;
	laberinto->totalAcertijos = nivel == 0 ? 2 : 4;
	laberinto->tiempoGracia = nivel == 0 ? 3.0f : 2.0f;
	laberinto->objetivoFila = -1;
	laberinto->objetivoColumna = -1;

	for(int i = 0; i < laberinto->filas; i++)
	{
		for(int j = 0; j < laberinto->columnas; j++)
		{
			laberinto->mapa[i][j] = mapa[i][j] - '0';

			if(laberinto->mapa[i][j] == ENTRADA)
			{
				laberinto->jugadorX = centroCelda(j);
				laberinto->jugadorZ = centroCelda(i);
			}

			if(laberinto->mapa[i][j] == INICIO_VILLANO)
			{
				laberinto->villanoX = centroCelda(j);
				laberinto->villanoZ = centroCelda(i);
				laberinto->mapa[i][j] = PASILLO;
			}
		}
	}
}

/* convertimos las coordenadas del escenario en una fila y una columna */
int celdaActual(const Laberinto *laberinto, float x, float z)
{
	int fila = (int)floorf(z/TAM_CELDA);
	int columna = (int)floorf(x/TAM_CELDA);

	if(fila < 0 || fila >= laberinto->filas || columna < 0 || columna >= laberinto->columnas)
	{
		return PARED;
	}

	return laberinto->mapa[fila][columna];
}

int celdaLibre(const Laberinto *laberinto,int fila,int columna,int salidaAbierta)
{
	if(fila < 0 || fila >= laberinto->filas || columna < 0 || columna >= laberinto->columnas)
	{
		return 0;
	}

	int celda = laberinto->mapa[fila][columna];
	if(celda >= PREGUNTA && celda <= ALTAR)
	{
		return (laberinto->puertasResueltas & (1u << (celda - PREGUNTA))) != 0;
	}
	return celda != PARED && (celda != SALIDA || salidaAbierta);
}
