#ifndef GRAFICOS_GC_H
#define GRAFICOS_GC_H
#include <GL/freeglut.h>
#include "texturas.h"

typedef enum { LUZ_LABERINTO, LUZ_ARENA, LUZ_HISTORIA, LUZ_RECUERDO } PerfilLuzGC;

void iniciarGraficosGC(PerfilLuzGC perfil);
void lucesGC(PerfilLuzGC perfil,float x,float y,float z);
void materialGC(float r,float g,float b,float ambiente,float especular,float brillo);
GLuint cargarTexturaGC(TipoTexturaGC tipo);
void cuboTexturizadoGC(float ancho,float alto,float profundidad,GLuint textura,float escalaUV);
int verificarGraficosGC(const char *escena,GLuint textura);

#endif
