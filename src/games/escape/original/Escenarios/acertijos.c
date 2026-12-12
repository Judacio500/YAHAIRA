#include <stddef.h>
#include "acertijos.h"
#include "laberinto.h"
#include "bancoAcertijos.h"

/* arbol de decision */
static NodoAcertijo nodos[16];
static NodoAcertijo *nodoActual;
static int nodosUsados, tipoActual, paso;
static int resueltos[4];
static const Pregunta *preguntas[4];

/* lista enlazada de reliquias */
static Reliquia reliquias[3];
static Reliquia *inventario;

/* reinicia los acertijos y el inventario al iniciar un nivel */
void iniciarAcertijos(int nivel)
{
	(void)nivel;
	nodoActual = NULL;
	tipoActual = 0;
	nodosUsados = 0;
	paso = 0;
	inventario = NULL;

	for(int i = 0; i < 4; i++)
	{
		resueltos[i] = 0;
		preguntas[i] = NULL;
	}
}

/* devuelve 1 si el acertijo indicado ya fue resuelto y 0 en caso contrario */
int acertijoResuelto(int tipo)
{
	return tipo >= PREGUNTA && tipo <= ALTAR && resueltos[tipo-PREGUNTA];
}

/* cuenta los acertijos que el jugador ha completado */
int totalResueltos(void)
{
	return resueltos[0]+resueltos[1]+resueltos[2]+resueltos[3];
}

/* reserva un nodo del arreglo de nodos y deja sus tres hijos vacios */
static NodoAcertijo *crearNodo(int resultado)
{
	NodoAcertijo *nodo = &nodos[nodosUsados++];
	nodo->resultado = resultado;

	for(int i = 0; i < 3; i++)
	{
		nodo->hijos[i] = NULL;
	}

	return nodo;
}

/* construye recursivamente el arbol de decision; 0 indica pregunta, 1 acierto final y -1 error */
static NodoAcertijo *crearArbol(const int *secuencia,int cantidad,int indice)
{
	if(indice == cantidad)
	{
		return crearNodo(1);
	}

	NodoAcertijo *nodo = crearNodo(0);

	for(int i = 0; i < 3; i++)
	{
		if(i == secuencia[indice])
		{
			nodo->hijos[i] = crearArbol(secuencia,cantidad,indice+1);
		}
		else
		{
			nodo->hijos[i] = crearNodo(-1);
		}
	}

	return nodo;
}

/* recorre la lista enlazada para contar las reliquias del inventario */
int cantidadReliquias(void)
{
	int cantidad = 0;
	Reliquia *aux = inventario;

	while(aux != NULL)
	{
		cantidad++;
		aux = aux->siguiente;
	}

	return cantidad;
}

/* agrega una reliquia al inicio de la lista enlazada si aun no hay tres */
int agregarReliquia(void)
{
	int cantidad = cantidadReliquias();

	if(cantidad >= 3)
	{
		return 0;
	}

	Reliquia *nueva = &reliquias[cantidad];
	nueva->id = cantidad+1;
	nueva->siguiente = inventario;
	inventario = nueva;
	return 1;
}

/* selecciona el acertijo y construye su arbol; el altar requiere tres reliquias */
int abrirAcertijo(int tipo)
{
	if(tipo < PREGUNTA || tipo > ALTAR || acertijoResuelto(tipo))
	{
		return 0;
	}

	if(tipo == ALTAR && cantidadReliquias() != 3)
	{
		return -1;
	}
	int indice = tipo-PREGUNTA;
	if(preguntas[indice] == NULL)
	{
		/* evita repetir incluso si el banco se vuelve a barajar a mitad del nivel */
		int repetida;
		do
		{
			preguntas[indice] = siguientePregunta();
			repetida = 0;
			for(int i = 0; i < 4; i++)
			{
				if(i != indice && preguntas[i] == preguntas[indice]) repetida = 1;
			}
		}while(repetida);
	}
	int respuesta[] = {preguntas[indice]->correcta};
	nodosUsados = 0;
	paso = 0;
	tipoActual = tipo;
	nodoActual = crearArbol(respuesta,1,0);

	return 1;
}

/* avanza por el hijo correspondiente a la respuesta y reinicia el arbol si hay un error */
int responderAcertijo(int opcion)
{
	if(nodoActual == NULL || opcion < 1 || opcion > 3)
	{
		return 0;
	}

	nodoActual = nodoActual->hijos[opcion-1];
	paso++;
	int resultado = nodoActual->resultado;

	if(resultado == 1)
	{
		resueltos[tipoActual-PREGUNTA] = 1;
		nodoActual = NULL;
	}
	else if(resultado == -1)
	{
		abrirAcertijo(tipoActual);
	}

	return resultado;
}

/* devuelve el titulo de la puerta activa */
const char *tituloAcertijo(void)
{
	return tipoActual == ALTAR ? "Altar de las reliquias" : "Acertijo de la puerta";
}

/* recupera la pregunta asignada a la puerta */
const char *preguntaAcertijo(void)
{
	if(tipoActual < PREGUNTA || tipoActual > ALTAR || !preguntas[tipoActual-PREGUNTA])
	{
		return "";
	}
	return preguntas[tipoActual-PREGUNTA]->pregunta;
}

/* devuelve la opcion indicada sin cambiar la pregunta al equivocarse */
const char *opcionAcertijo(int opcion)
{
	if(opcion < 0 || opcion > 2 || tipoActual < PREGUNTA || tipoActual > ALTAR || !preguntas[tipoActual-PREGUNTA])
	{
		return "";
	}
	return preguntas[tipoActual-PREGUNTA]->opciones[opcion];
}

/* cierra el acertijo dejando de apuntar al nodo actual del arbol */
void cerrarAcertijo(void)
{
	nodoActual = NULL;
}

/* devuelve la cantidad de respuestas consecutivas del intento actual */
int pasoAcertijo(void)
{
	return paso;
}
