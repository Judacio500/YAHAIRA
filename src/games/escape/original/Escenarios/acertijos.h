#ifndef ACERTIJOS_H
#define ACERTIJOS_H

typedef struct NodoAcertijo
{
	int resultado;
	struct NodoAcertijo *hijos[3];
} NodoAcertijo;

typedef struct Reliquia
{
	int id;
	struct Reliquia *siguiente;
} Reliquia;


void iniciarAcertijos(int nivel);
int acertijoResuelto(int tipo);
int totalResueltos(void);
int abrirAcertijo(int tipo);
int responderAcertijo(int opcion);
const char *preguntaAcertijo(void);
const char *opcionAcertijo(int opcion);
const char *tituloAcertijo(void);
int cantidadReliquias(void);
int pasoAcertijo(void);
int agregarReliquia(void);
void cerrarAcertijo(void);

#endif
