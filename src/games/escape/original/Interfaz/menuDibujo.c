#include <GL/freeglut.h>
#include <GL/glu.h>
#include "menu.h"

/* guarda matrices y estados antes de dibujar la interfaz 2d */
static void iniciarInterfaz(int ancho,int alto)
{
	glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT|GL_COLOR_BUFFER_BIT);
	glDisable(GL_LIGHTING);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_TEXTURE_2D);
	glDisable(GL_BLEND);
	glMatrixMode(GL_PROJECTION);
	glPushMatrix(); glLoadIdentity(); gluOrtho2D(0,ancho,0,alto);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix(); glLoadIdentity();
}

/* recupera las matrices y los estados graficos de la escena */
static void terminarInterfaz(void)
{
	glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix();
	glMatrixMode(GL_MODELVIEW); glPopAttrib();
}

/* dibuja un rectangulo de color */
static void rect(float x,float y,float w,float h)
{
	glBegin(GL_QUADS);
		glVertex2f(x,y); glVertex2f(x+w,y);
		glVertex2f(x+w,y+h); glVertex2f(x,y+h);
	glEnd();
}

/* centra el texto y utiliza una fuente menor si es necesario */
static void texto(float x,float y,float disponible,const char *s,void *fuente)
{
	int w=0;
	for(const char *p=s;*p;p++) w+=glutBitmapWidth(fuente,(unsigned char)*p);
	if(w>disponible)
	{
		fuente=GLUT_BITMAP_HELVETICA_12;
		w=0;
		for(const char *p=s;*p;p++) w+=glutBitmapWidth(fuente,(unsigned char)*p);
	}
	glRasterPos2f(x-w/2.0f,y);
	for(;*s;s++) glutBitmapCharacter(fuente,(unsigned char)*s);
}

/* dibuja el marco dorado y el texto de cada boton */
static void dibujarBotones(PantallaMenu pantalla,int ancho,int alto,int pausa)
{
	BotonMenu b[4];
	int n=botonesMenu(pantalla,ancho,alto,pausa,b);
	for(int i=0;i<n;i++)
	{
		glColor3f(b[i].activo?.67f:.27f,b[i].activo?.48f:.24f,b[i].activo?.25f:.20f);
		rect(b[i].x,b[i].y,b[i].ancho,b[i].alto);
		glColor3f(.15f,.105f,.065f);
		rect(b[i].x+2,b[i].y+2,b[i].ancho-4,b[i].alto-4);
		glColor3f(b[i].activo?1:.48f,b[i].activo?.86f:.42f,b[i].activo?.57f:.35f);
		texto(b[i].x+b[i].ancho/2,b[i].y+b[i].alto/2-6,b[i].ancho-10,b[i].texto,GLUT_BITMAP_HELVETICA_18);
	}
}

/* fondo de templo en 2d: no requiere imagenes ni recursos adicionales */
static void fondo(int w,int h)
{
	glBegin(GL_QUADS);
		glColor3f(.045f,.035f,.028f); glVertex2f(0,0); glVertex2f(w,0);
		glColor3f(.19f,.12f,.07f); glVertex2f(w,h); glVertex2f(0,h);
	glEnd();
	for(int lado=0;lado<2;lado++)
	{
		float x=lado?w*.87f:w*.055f;
		glColor3f(.10f,.07f,.045f); rect(x,0,w*.075f,h);
		glColor3f(.30f,.21f,.12f); rect(x,0,3,h); rect(x+w*.075f-3,0,3,h);
		for(int i=1;i<8;i++)
		{
			glColor3f(.22f,.15f,.085f); rect(x,h*i/8.0f,w*.075f,3);
		}
	}
	glColor3f(.59f,.40f,.19f); rect(w*.16f,h*.66f,w*.68f,2); rect(w*.16f,h*.095f,w*.68f,2);
}

/* pantallas principal, selector de niveles y ayuda */
void dibujarMenu(PantallaMenu pantalla,int ancho,int alto,const char *mensaje)
{
	iniciarInterfaz(ancho,alto);
	fondo(ancho,alto);
	float cx=ancho/2.0f;
	glColor3f(1,.82f,.49f);
	texto(cx,alto*.88f,ancho*.85f,"ESCAPE THE MAW",GLUT_BITMAP_HELVETICA_18);
	glColor3f(.86f,.74f,.55f);
	texto(cx,alto*.82f,ancho*.85f,"La maldicion del dios caido",GLUT_BITMAP_HELVETICA_18);
	if(pantalla==MENU_CONTROLES)
	{
		const char *lineas[]={"LABERINTO: W A S D - mover | Flechas - girar", "C - cambiar camara | V - mirar atras | M - mapa", "E - interactuar | 1, 2, 3 - responder", "COMBATE: W A S D / flechas | Espacio o clic - disparar", "P - pausa / reanudar | R - reiniciar | L - regresar", "CINEMATICAS: P - pausa / reanudar | R - repetir | L - salir"};
		for(int i=0;i<6;i++) texto(cx,alto*(.60f-i*.062f),ancho*.84f,lineas[i],GLUT_BITMAP_HELVETICA_18);
	}
	else texto(cx,alto*.70f,ancho*.85f,pantalla==MENU_NIVELES?"Selecciona el nivel":"Menu principal",GLUT_BITMAP_HELVETICA_18);
	dibujarBotones(pantalla,ancho,alto,0);
	if(pantalla==MENU_NIVELES) texto(cx,alto*.245f,ancho*.85f,"Nivel 0: Extra, mega, duper facil",GLUT_BITMAP_HELVETICA_12);
	glColor3f(.78f,.64f,.44f);
	texto(cx,alto*.052f,ancho*.9f,"Yahaira Garcia Martinez  |  Universidad Veracruzana",GLUT_BITMAP_HELVETICA_12);
	if(mensaje && *mensaje)
	{
		glColor3f(1,.67f,.35f); texto(cx,alto*.105f,ancho*.94f,mensaje,GLUT_BITMAP_HELVETICA_12);
	}
	terminarInterfaz();
}

/* muestra los controles de la escena sin modificar su reloj */
void dibujarControlesCine(int ancho,int alto,int pausa)
{
	iniciarInterfaz(ancho,alto);
	dibujarBotones(MENU_CINEMATICA,ancho,alto,pausa);
	terminarInterfaz();
}
