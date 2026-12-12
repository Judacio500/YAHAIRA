#include <math.h>
#include "camaraJugador.h"

#define PI 3.14159265f
#define RADIO_CAMARA 0.17f
#define DISTANCIA_CAMARA 2.55f
#define PASO_CAMARA 0.04f

/* verifica un margen alrededor de la camara contra los bloques del mapa */
static int espacioCamara(const Laberinto *laberinto,float x,float z,int salidaAbierta)
{
	int filaMin=(int)floorf((z-RADIO_CAMARA)/TAM_CELDA);
	int filaMax=(int)floorf((z+RADIO_CAMARA)/TAM_CELDA);
	int colMin=(int)floorf((x-RADIO_CAMARA)/TAM_CELDA);
	int colMax=(int)floorf((x+RADIO_CAMARA)/TAM_CELDA);

	for(int f=filaMin;f<=filaMax;f++)
	{
		for(int c=colMin;c<=colMax;c++)
		{
			if(!celdaLibre(laberinto,f,c,salidaAbierta)) return 0;
		}
	}
	return 1;
}

/* recorta la distancia de seguimiento antes del primer obstaculo */
CamaraJugador calcularCamaraJugador(const Laberinto *laberinto,float angulo,int salidaAbierta)
{
	float rad=angulo*PI/180.0f;
	float dx=sinf(rad),dz=cosf(rad);
	float distancia=0;
	float x=laberinto->jugadorX,z=laberinto->jugadorZ;

	for(float d=PASO_CAMARA;d<=DISTANCIA_CAMARA;d+=PASO_CAMARA)
	{
		if(!espacioCamara(laberinto,x-dx*d,z-dz*d,salidaAbierta)) break;
		distancia=d;
	}

	/* en un rincon se eleva la vista, sin salir por el techo */
	float cerca=1.0f-fminf(distancia/1.25f,1.0f);
	CamaraJugador camara={
		x-dx*distancia,2.25f+0.35f*cerca,z-dz*distancia,
		x+dx*(0.45f-0.25f*cerca),0.92f-0.12f*cerca,z+dz*(0.45f-0.25f*cerca),
		distancia
	};
	return camara;
}
