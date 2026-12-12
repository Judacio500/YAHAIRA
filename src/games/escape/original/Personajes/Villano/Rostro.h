#ifndef ROSTRO_H
#define ROSTRO_H

#include "Grafo.h"

extern NODO mallaFacial[CAPACIDAD];
extern int totalNodos;

extern int conexiones[][3];
extern int totalConexiones;

extern int estadoExpresion;

int lecturaArchivo(NODO *catalogo, int *total);
void obtenerTraslacion(int id, float *tx, float *ty, float *tz);

/* geometria compartida por la fase 3, la arena y las pruebas */
#define TRIANGULOS_ORIGINALES 81
#define INICIO_CUENCA 117
PUNTO verticeFacial(int id,int reflejo,int origen,int destino,float mezcla);
void trianguloFacial(int indice,int reflejo,int origen,int destino,float mezcla,PUNTO puntos[3],int ids[3]);
int normalFacial(PUNTO a,PUNTO b,PUNTO c,PUNTO *normal);
void texturaFacial(int triangulo,int id,float *u,float *v);
#endif
