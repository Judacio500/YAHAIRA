#include <math.h>
#include <GL/freeglut.h>
#include <GL/glu.h>
#include "cinematicas.h"
#include "../Graficos/graficos.h"
#include "../Historia/historia.h"
#include "../Arena/villanoArena.h"

#define PI_CINE 3.14159265f

/* fotogramas clave: tiempo, posicion del rostro, inclinacion, camara y expresion */
typedef struct
{
	float tiempo,x,y,z,giro,camX,camY,camZ,mirada;
	int expresion;
} Fotograma;

/* recupera los golpes del pasillo y termina mostrando la cabeza cerrada */
static const Fotograma alerta[] = {
	{0,0,1.45f,2,0,0,1.6f,6.5f,0,1},
	{1.4f,0,1.45f,2.4f,0,0,1.6f,6.4f,0,1},
	{2.7f,0,1.5f,2.8f,0,0,1.6f,6.4f,0,2},
	{3.4f,-0.9f,1.45f,3.0f,-18,0,1.6f,6.5f,0,2},
	{4.1f,0,1.7f,3.2f,0,0,1.6f,6.5f,0,2},
	{4.8f,0.9f,1.45f,3.4f,18,0,1.6f,6.6f,0,2},
	{5.5f,0,1.45f,3.5f,0,0,1.6f,6.6f,0,3},
	{7.5f,0,1.45f,3.5f,0,0,1.6f,6.6f,0,3},
	{8,0,1.45f,3.5f,0,0,1.6f,6.6f,180,3}
};

/* la cabeza avanza hacia los ojos del jugador antes de la oscuridad */
static const Fotograma derrota[] = {
	{0,0,1.45f,2,0,0,1.6f,6.5f,0,1},
	{0.85f,0,1.45f,3,0,0,1.6f,6.5f,0,3},
	{1.6f,0,1.6f,4.2f,0,0,1.6f,6.5f,0,3},
	{2.5f,0,1.6f,6.25f,0,0,1.6f,6.5f,0,3},
	{4,0,1.6f,6.25f,0,0,1.6f,6.5f,0,3}
};

/* alterna la sonrisa y el enojo hasta que se derrumba el techo */
static const Fotograma salida[] = {
	{0,0,1.45f,2,0,0,1.6f,6.5f,0,2},
	{2,0,1.5f,2.7f,0,0,1.65f,6.6f,0,3},
	{3,0,1.45f,3,0,0,1.6f,6.6f,0,2},
	{4,-0.9f,1.45f,3.2f,-22,0,1.6f,6.7f,0,3},
	{4.7f,0,1.65f,3.3f,0,0,1.6f,6.7f,0,3},
	{5.4f,0.9f,1.45f,3.4f,22,0,1.6f,6.7f,0,3},
	{6.1f,0,1.7f,3.5f,0,0,1.6f,6.8f,0,2},
	{6.8f,-0.9f,1.45f,3.6f,-22,0,1.6f,6.8f,0,3},
	{7.4f,0,1.45f,3.6f,0,0,1.6f,6.9f,0,3},
	{9.4f,0,0.55f,3.6f,-12,0,1.6f,7.1f,0,3},
	{12,0,0.55f,3.6f,-12,0,1.6f,7.2f,0,3}
};

/* funciones graficas reutilizadas del laberinto */
void material(float r,float g,float b,float brillo);
void pieza(float x,float y,float z,float ancho,float alto,float profundidad);
void cuboTextura(float ancho,float alto,float profundidad,GLuint textura);
void texto(float x,float y,const char *cadena);
void rectangulo(float x,float y,float ancho,float alto);

/* calcula una interpolacion lineal entre dos valores */
static float interpolar(float a,float b,float t)
{
	return a+(b-a)*t;
}

/* busca los dos fotogramas correspondientes al tiempo actual */
static void buscarFotogramas(const Cinematica *cine,const Fotograma **a,const Fotograma **b,float *mezcla)
{
	const Fotograma *tabla = derrota;
	int total = sizeof(derrota)/sizeof(derrota[0]);
	if(cine->tipo == CINE_ALERTA)
	{
		tabla = alerta;
		total = sizeof(alerta)/sizeof(alerta[0]);
	}
	else if(cine->tipo == CINE_DERROTA)
	{
		tabla = derrota;
		total = sizeof(derrota)/sizeof(derrota[0]);
	}
	else if(cine->tipo == CINE_SALIDA)
	{
		tabla = salida;
		total = sizeof(salida)/sizeof(salida[0]);
	}
	int i = 0;
	while(i+1 < total-1 && cine->tiempo > tabla[i+1].tiempo) i++;
	*a = &tabla[i];
	*b = &tabla[i+1];
	*mezcla = fminf(1,fmaxf(0,(cine->tiempo-(*a)->tiempo)/((*b)->tiempo-(*a)->tiempo)));
}

/* coloca un bloque texturizado del pasillo */
static void bloque(float x,float y,float z,float a,float h,float p,GLuint textura)
{
	glPushMatrix();
		glTranslatef(x,y,z);
		cuboTextura(a,h,p,textura);
	glPopMatrix();
}

/* escenario temporal: no modifica la matriz ni las colisiones del laberinto */
static void dibujarPasillo(const Cinematica *cine,GLuint textura)
{
	material(0.85f,0.75f,0.62f,8);
	bloque(0,-0.12f,4.5f,3.2f,0.24f,9,textura);
	for(int i = 0; i < 6; i++)
	{
		float z = 0.75f+i*1.5f;
		bloque(-1.65f,1.5f,z,0.3f,3,1.5f,textura);
		bloque(1.65f,1.5f,z,0.3f,3,1.5f,textura);
		if(cine->tipo != CINE_SALIDA || cine->tiempo < 7.4f || i < 1 || i > 3)
		{
			bloque(0,3.12f,z,3.3f,0.24f,1.5f,textura);
		}
	}
	bloque(0,1.5f,-0.15f,3.3f,3,0.3f,textura);
	material(0.48f,0.29f,0.12f,12);
	bloque(0,1.5f,8.95f,3.2f,3,0.25f,textura);
	material(1,0.72f,0.13f,50);
	pieza(0,1.5f,8.78f,0.65f,0.65f,0.08f);
}

/* dibuja fragmentos con caida acelerada y rotacion, sin destruir el mapa */
static void dibujarEscombros(float tiempo,GLuint textura)
{
	material(0.8f,0.65f,0.48f,8);
	for(int i = 0; i < 24; i++)
	{
		float t = tiempo-7.4f-(i%6)*0.12f;
		if(t < 0) continue;
		float x = ((i%5)-2)*0.44f;
		float z = 2.45f+(i/5)*0.48f;
		float tam = 0.31f+(i%3)*0.07f;
		float y = fmaxf(tam*0.55f+(i%3)*0.12f,3.1f-2.8f*t*t);
		glPushMatrix();
			glTranslatef(x,y,z);
			glRotatef(fminf(t,1.1f)*(70+i*12),1,0.4f,0.6f);
			cuboTextura(tam,tam*0.8f,tam*1.2f,textura);
		glPopMatrix();
	}
}

/* inicia la proyeccion ortografica para subtitulos y fundidos */
static void iniciarPantalla(int ancho,int alto)
{
	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
	glDisable(GL_LIGHTING);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_TEXTURE_2D);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0,ancho,0,alto);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();
}

/* recupera la proyeccion anterior */
static void terminarPantalla(void)
{
	glPopMatrix();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPopAttrib();
}

/* muestra el game over durante y despues del ataque */
static void mensajeGameOver(int ancho,int alto,int porTiempo,int botones)
{
	glColor3f(0,0,0);
	rectangulo(0,0,ancho,alto);
	glColor3f(0.95f,0.15f,0.1f);
	texto(ancho/2.0f-55,alto/2.0f+30,"GAME OVER");
	if(botones)
	{
		glColor3f(1,1,1);
		texto(ancho/2.0f-115,alto/2.0f,porTiempo ? "Se termino el tiempo." : "El villano te alcanzo.");
		texto(ancho/2.0f-145,alto/2.0f-40,"R: reintentar | L: regresar");
		glColor3f(0.35f,0.25f,0.15f);
		rectangulo(ancho/2.0f-65,alto-38,130,28);
		glColor3f(1,1,1);
		texto(ancho/2.0f-54,alto-29,"Regresar (L)");
	}
}

/* pantalla final de derrota hasta que el jugador decida regresar */
void dibujarGameOver(int ancho,int alto,int porTiempo)
{
	iniciarPantalla(ancho,alto);
	mensajeGameOver(ancho,alto,porTiempo,1);
	terminarPantalla();
}

/* dibuja la escena usando la camara y las expresiones interpoladas */
void dibujarCinematica(const Cinematica *cine,int ancho,int alto,unsigned int textura,int rostroCargado)
{
	TramoCine tramo=escenaActual(&cine->cola);
	if(cine->tipo == CINE_SALIDA && tramo != TRAMO_DERRUMBE)
	{
		dibujarHistoria(tramo,cine->tiempo-12.0f,ancho,alto);
		return;
	}
	const Fotograma *a,*b;
	float m;
	buscarFotogramas(cine,&a,&b,&m);
	float x = interpolar(a->x,b->x,m), y = interpolar(a->y,b->y,m), z = interpolar(a->z,b->z,m);
	float cx = interpolar(a->camX,b->camX,m), cy = interpolar(a->camY,b->camY,m), cz = interpolar(a->camZ,b->camZ,m);
	float mirada = interpolar(a->mirada,b->mirada,m)*PI_CINE/180.0f;
	float golpe = fabsf(x) > 0.65f ? 0.045f*sinf(cine->tiempo*65) : 0;
	if(cine->tipo == CINE_SALIDA && cine->tiempo >= 7.4f && cine->tiempo < 9.4f) golpe = 0.07f*sinf(cine->tiempo*48);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluPerspective(65,(float)ancho/alto,0.06,50);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	gluLookAt(cx+golpe,cy+golpe,cz,cx+sinf(mirada),cy,cz-cosf(mirada),0,1,0);
	lucesGC(LUZ_HISTORIA,cx,2.4f,cz);
	dibujarPasillo(cine,textura);
	glPushMatrix();
		glTranslatef(x,y,z);
		glRotatef(interpolar(a->giro,b->giro,m),0,0,1);
		/* gira el modelo en el centro del pasillo sin atravesar paredes */
		if(cine->tipo==CINE_ALERTA && cine->tiempo>=5.5f)
		{
			float giro=fminf(1,(cine->tiempo-5.5f)/2.0f);
			glRotatef(360.0f*giro,0,1,0);
		}
		glScalef(0.78f,0.78f,0.78f);
		if(rostroCargado) dibujarRostroInterpolado(a->expresion,b->expresion,m);
		else
		{
			material(0.45f,0.13f,0.1f,25);
			glutSolidSphere(0.66,20,16);
		}
	glPopMatrix();
	if(cine->tipo == CINE_SALIDA) dibujarEscombros(cine->tiempo,textura);
	iniciarPantalla(ancho,alto);
	if(cine->tipo == CINE_DERROTA && cine->tiempo >= 2.5f)
	{
		mensajeGameOver(ancho,alto,0,0);
	}
	else
	{
		glColor3f(0,0,0);
		rectangulo(0,alto-55,ancho,55);
		rectangulo(0,0,ancho,65);
		glColor3f(1,0.85f,0.62f);
		const char *frase = "No mires atras...";
		if(cine->tipo == CINE_DERROTA) frase = "No hay escapatoria...";
		else if(cine->tipo == CINE_ALERTA) frase = cine->tiempo < 5.5f ? "Las paredes retumban... se acerca!" : cine->tiempo < 7.5f ? "La criatura te ha encontrado..." : "Apurate!";
		else frase = cine->tiempo < 2.7f ? "Diamante obtenido! Inventario: 1 diamante." : cine->tiempo >= 7.4f ? "El techo se derrumba sobre la cabeza!" : "Su sonrisa se transforma en rabia.";
		texto(20,25,frase);
		if(cine->tipo==CINE_ALERTA) texto(20,alto-30,"PELIGRO - tiempo de la partida detenido");
		if(cine->tipo == CINE_SALIDA && cine->tiempo > 10.5f)
		{
			glColor4f(0,0,0,(cine->tiempo-10.5f)/1.5f);
			rectangulo(0,0,ancho,alto);
		}
	}
	terminarPantalla();
}

/* indica visualmente que el reloj de la cinematica esta congelado */
void dibujarPausaCine(int ancho,int alto)
{
	iniciarPantalla(ancho,alto);
	glColor3f(0,0,0);
	rectangulo(ancho/2.0f-115,alto/2.0f-20,230,40);
	glColor3f(1,0.85f,0.60f);
	texto(ancho/2.0f-105,alto/2.0f-5,"PAUSA - P para continuar");
	terminarPantalla();
}
