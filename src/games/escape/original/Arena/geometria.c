#include <math.h>
#include "arena.h"

/* posiciones compartidas por el dibujo y las colisiones de las columnas */
const float columnas[TOTAL_COLUMNAS][2] = {
	{6,8}, {24,8}, {6,22}, {24,22}
};

/* comprueba que el circulo no toque una pared ni la base de una columna */
int posicionLibreArena(float x,float z,float radio)
{
	if(x-radio < 1 || x+radio > TAM_ARENA-1 || z-radio < 1 || z+radio > TAM_ARENA-1)
	{
		return 0;
	}

	for(int i = 0; i < TOTAL_COLUMNAS; i++)
	{
		float dx = fmaxf(fabsf(x-columnas[i][0])-RADIO_COLUMNA,0);
		float dz = fmaxf(fabsf(z-columnas[i][1])-RADIO_COLUMNA,0);

		if(dx*dx+dz*dz <= radio*radio)
		{
			return 0;
		}
	}

	return 1;
}
