#include <stdlib.h>
#include <time.h>
#include "bancoAcertijos.h"

/* preguntas de texto con el indice correcto de 0 a 2 */
static const Pregunta banco[] = {
	{"Que instrumento indica el norte?",{"1 - Brujula","2 - Reloj","3 - Martillo"},0},
	{"Tengo ciudades sin casas y rios sin agua. Que soy?",{"1 - Una llave","2 - Un mapa","3 - Una roca"},1},
	{"Que herramienta limpia una reliquia sin rasparla?",{"1 - Pico","2 - Sierra","3 - Brocha"},2},
	{"Cuanto mas me quitas, mas grande me hago. Que soy?",{"1 - Un agujero","2 - Una sombra","3 - Una piedra"},0},
	{"Que usas para iluminar un pasillo oscuro?",{"1 - Cuerda","2 - Linterna","3 - Moneda"},1},
	{"Que objeto sirve para abrir una cerradura?",{"1 - Una taza","2 - Un libro","3 - Una llave"},2},
	{"Que estudia un arqueologo?",{"1 - Restos de sociedades antiguas","2 - El clima de manana","3 - Los planetas"},0},
	{"Que tiene dientes pero no puede morder?",{"1 - Una mesa","2 - Un peine","3 - Una botella"},1},
	{"Que se rompe cuando dices su nombre?",{"1 - Una piedra","2 - Una puerta","3 - El silencio"},2},
	{"Que sube y baja pero permanece en su lugar?",{"1 - Una escalera","2 - Un caballo","3 - Una nube"},0},
	{"Que tiene manos pero no puede aplaudir?",{"1 - Una mochila","2 - Un reloj","3 - Una moneda"},1},
	{"Que se hace mas mojado mientras seca?",{"1 - Una vela","2 - Una llave","3 - Una toalla"},2},
	{"Que puedes atrapar pero no lanzar?",{"1 - Un resfriado","2 - Una pelota","3 - Una piedra"},0},
	{"Que tiene cuello pero no cabeza?",{"1 - Una silla","2 - Una botella","3 - Un mapa"},1},
	{"Que tiene hojas pero no es un arbol?",{"1 - Una taza","2 - Una roca","3 - Un libro"},2},
	{"Si tienes tres antorchas y apagas una, cuantas quedan?",{"1 - Tres","2 - Dos","3 - Una"},0},
	{"Que objeto indica la hora?",{"1 - Una pala","2 - Un reloj","3 - Una brocha"},1},
	{"Que atraviesa un cristal sin romperlo?",{"1 - Una piedra","2 - Una llave","3 - La luz"},2}
};
#define TOTAL_PREGUNTAS (sizeof(banco)/sizeof(banco[0]))
static int orden[TOTAL_PREGUNTAS];
static size_t cursor = TOTAL_PREGUNTAS;
static int sembrado, ultima = -1;

/* baraja los indices con Fisher-Yates para no repetir preguntas */
static void barajar(void)
{
	if(!sembrado)
	{
		srand((unsigned int)time(NULL));
		sembrado = 1;
	}
	for(size_t i = 0; i < TOTAL_PREGUNTAS; i++)
	{
		orden[i] = (int)i;
	}
	for(size_t i = TOTAL_PREGUNTAS-1; i > 0; i--)
	{
		size_t j = (size_t)rand()%(i+1);
		int aux = orden[i];
		orden[i] = orden[j];
		orden[j] = aux;
	}
	if(orden[0] == ultima)
	{
		int aux = orden[0];
		orden[0] = orden[1];
		orden[1] = aux;
	}
	cursor = 0;
}

/* toma la siguiente pregunta y vuelve a barajar al agotar el banco */
const Pregunta *siguientePregunta(void)
{
	if(cursor == TOTAL_PREGUNTAS)
	{
		barajar();
	}
	ultima = orden[cursor++];
	return &banco[ultima];
}
