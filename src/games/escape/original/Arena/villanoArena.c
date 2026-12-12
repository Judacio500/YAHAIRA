#include <stdio.h>
#include <math.h>
#include <GL/freeglut.h>
#include "Rostro.h"
#include "Textura.h"
#include "arena.h"
#include "../Graficos/graficos.h"
#include "villanoArena.h"

#ifndef RUTA_COORDENADAS
#define RUTA_COORDENADAS "client/assets/Modelos/coordenadas.txt"
#endif

static int cargado = 0;

/* carga el archivo original sin depender de la carpeta del programa anterior */
int iniciarVillanoArena(void)
{
	FILE *archivo = fopen(RUTA_COORDENADAS,"r");
	if(archivo == NULL)
	{
		fprintf(stderr,"Villano: no se pudo abrir %s\n",RUTA_COORDENADAS);
		return 0;
	}

	char linea[160];
	totalNodos = 0;
	while(fgets(linea,sizeof(linea),archivo) != NULL && totalNodos < CAPACIDAD)
	{
		NODO *nodo = &mallaFacial[totalNodos];
		if(sscanf(linea,"%f %f %f %39s",&nodo->coordenada.x,&nodo->coordenada.y,&nodo->coordenada.z,nodo->nombreAnatomico) == 4)
		{
			nodo->key = totalNodos;
			nodo->aristas = NULL;
			totalNodos++;
		}
	}
	fclose(archivo);

	/* verifica los indices antes de crear las conexiones del grafo */
	if(totalNodos == 0 || totalConexiones == 0)
	{
		return 0;
	}
	for(int i = 0; i < totalConexiones; i++)
	{
		for(int j = 0; j < 3; j++)
		{
			if(conexiones[i][j] < 0 || conexiones[i][j] >= totalNodos)
			{
				return 0;
			}
		}
	}

	/* cada lado del triangulo representa una conexion entre vertices */
	int conectados[CAPACIDAD][CAPACIDAD] = {0};
	for(int i = 0; i < totalConexiones; i++)
	{
		for(int j = 0; j < 3; j++)
		{
			int origen = conexiones[i][j];
			int destino = conexiones[i][(j+1)%3];
			if(origen != destino && !conectados[origen][destino])
			{
				unirNodos(mallaFacial,origen,destino,10);
				unirNodos(mallaFacial,destino,origen,10);
				conectados[origen][destino] = conectados[destino][origen] = 1;
			}
		}
	}
	cargar_textura();
	cargado = 1;
	fprintf(stderr,"Villano cargado: %d vertices y %d triangulos por mitad.\n",totalNodos,totalConexiones);
	if(totalNodos==70 && totalConexiones==123)
		fprintf(stderr,"Villano: version de malla cerrada (246 triangulos completos).\n");
	else
		fprintf(stderr,"Villano: verifica que instalaste la version de malla cerrada.\n");
	return 1;
}

/* dibuja la malla cerrada usando las normales de la fase 3 */
static void mallaRostro(int reflejo,int origen,int destino,float mezcla)
{
	glBegin(GL_TRIANGLES);
	for(int i = 0; i < totalConexiones; i++)
	{
		PUNTO puntos[3],normal;
		int ids[3];
		trianguloFacial(i,reflejo,origen,destino,mezcla,puntos,ids);
		if(!normalFacial(puntos[0],puntos[1],puntos[2],&normal)) continue;
		glNormal3f(normal.x,normal.y,normal.z);
		for(int j = 0; j < 3; j++)
		{
			float u,v;
			texturaFacial(i,ids[j],&u,&v);
			glTexCoord2f(u,v);
			glVertex3f(puntos[j].x,puntos[j].y,puntos[j].z);
		}
	}
	glEnd();
}

/* dibuja un circulo con profundidad para el iris y la pupila */
static void circulo(float x,float y,float z,float radioX,float radioY)
{
	glBegin(GL_TRIANGLE_FAN);
		glVertex3f(x,y,z);
		for(int i = 0; i <= 36; i++)
		{
			float angulo = 6.2831853f*i/36;
			glVertex3f(x+radioX*cosf(angulo),y+radioY*sinf(angulo),z);
		}
	glEnd();
}

/* recupera los colores del ojo original sin desactivar la prueba de profundidad */
static void ojoRostro(float x)
{
	glColor3f(0.02f,0.02f,0.02f);
	circulo(x,0.21f,0.065f,0.115f,0.065f);
	glColor3f(0.95f,0.80f,0.05f);
	circulo(x,0.21f,0.069f,0.048f,0.048f);
	glColor3f(0.45f,0,0.10f);
	circulo(x,0.21f,0.072f,0.024f,0.024f);
	glColor3f(1,1,1);
	circulo(x+0.009f,0.22f,0.075f,0.006f,0.006f);
}

/* dibuja solo el modelo; el main de la arena conserva las luces y la camara */
void dibujarRostroInterpolado(int origen,int destino,float mezcla)
{
	if(!cargado)
	{
		return;
	}
	int anterior = estadoExpresion;
	mezcla = fmaxf(0,fminf(1,mezcla));
	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_POLYGON_BIT);
	glPushMatrix();
		glScalef(1.45f,1.0f,1.5f);
		glTranslatef(0,-0.088f,0);
		glEnable(GL_NORMALIZE);
		glEnable(GL_LIGHTING);
		glDisable(GL_CULL_FACE);
		glDisable(GL_COLOR_MATERIAL);
		/* piel rugosa: reflejo moderado, sin cambiar la textura original */
		materialGC(1,1,1,.42f,.25f,24);
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D,texture_id);
		glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
		glColor3f(1,1,1);
		mallaRostro(1,origen,destino,mezcla);
		mallaRostro(-1,origen,destino,mezcla);
		glDisable(GL_TEXTURE_2D);
		glDisable(GL_LIGHTING);
		ojoRostro(0.26f);
		ojoRostro(-0.26f);
	glPopMatrix();
	glPopAttrib();
	estadoExpresion = anterior;
}

/* conserva la funcion original utilizada por la arena */
void dibujarRostroArena(int expresion,float mezcla)
{
	dibujarRostroInterpolado(1,expresion,mezcla);
}

/* libera los recursos del rostro una sola vez */
void liberarVillanoArena(void)
{
	if(cargado)
	{
		glDeleteTextures(1,&texture_id);
		texture_id = 0;
		liberarGrafo(mallaFacial,totalNodos,CAPACIDAD);
		cargado = 0;
	}
}
