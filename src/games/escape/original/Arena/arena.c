#include <GL/freeglut.h>
#include "arena.h"
#include "../Graficos/graficos.h"


static GLuint texturaLadrillo,texturaPiso,texturaPuerta;

/* Carga las texturas de ladrillo, piso y madera mediante
   las funciones del modulo de graficos, guarda sus
   identificadores y verifica que se hayan cargado
   correctamente para utilizarlas en la arena. */
void cargarTexturasArena(void)
{
	texturaLadrillo=cargarTexturaGC(TEX_MURO);
	texturaPiso=cargarTexturaGC(TEX_PISO);
	texturaPuerta=cargarTexturaGC(TEX_MADERA);
	verificarGraficosGC("Arena",texturaLadrillo);
	verificarGraficosGC("Piso arena",texturaPiso);
	verificarGraficosGC("Puerta arena",texturaPuerta);
}

/* Elimina las texturas de la arena de la memoria grafica
   mediante glDeleteTextures y establece sus identificadores
   en cero para evitar utilizar recursos que ya fueron
   liberados. */
void liberarTexturasArena(void)
{
	glDeleteTextures(1,&texturaLadrillo);
	glDeleteTextures(1,&texturaPiso);
	glDeleteTextures(1,&texturaPuerta);
	texturaLadrillo = texturaPiso = texturaPuerta = 0;
}

/* asigna las propiedades ambientales, difusas, especulares y de brillo */
void materialArena(float r,float g,float b,float brillo)
{
	materialGC(r,g,b,.35f,brillo>=40?.62f:brillo>=20?.25f:.09f,brillo);
}

/* dibuja un cubo con normales y coordenadas de textura en sus seis caras */
static void cuboTextura(float ancho,float alto,float profundidad,GLuint textura)
{
	cuboTexturizadoGC(ancho,alto,profundidad,textura,.5f);
}

/* coloca un cubo texturizado en una posicion del escenario */
static void pieza(float x,float y,float z,float ancho,float alto,float profundidad,GLuint textura)
{
	glPushMatrix();
		glTranslatef(x,y,z);
		cuboTextura(ancho,alto,profundidad,textura);
	glPopMatrix();
}

/* dibuja la base, el cuerpo y el capitel de una columna */
static void columna(float x,float z)
{
	glPushMatrix();
		glTranslatef(x,0,z);
		pieza(0,0.2f,0,2,0.4f,2,texturaPiso);
		pieza(0,2.5f,0,1.5f,4.2f,1.5f,texturaLadrillo);
		pieza(0,4.8f,0,2,0.4f,2,texturaPiso);
	glPopMatrix();
}

/* dibuja una antorcha decorativa con una llama que no es fuente de luz */
static void antorcha(float x,float z)
{
	glPushMatrix();
		glTranslatef(x,2.8f,z);
		materialArena(0.35f,0.18f,0.08f,8);
		glPushMatrix();
			glScalef(0.14f,0.65f,0.14f);
			glutSolidCube(1);
		glPopMatrix();
		glTranslatef(0,0.45f,0);
		glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
			glDisable(GL_LIGHTING);
			glColor3f(1,0.53f,0.12f);
			glScalef(0.16f,0.35f,0.16f);
			glutSolidSphere(1,12,8);
		glPopAttrib();
	glPopMatrix();
}

/* Construye el escenario completo de la arena utilizando
   piezas texturizadas para formar el piso, las cuatro
   paredes, una plataforma y una puerta decorativa.
   Recorre un arreglo de coordenadas para colocar las
   columnas y agrega cuatro antorchas como decoracion. */
void dibujarArena(void)
{
	materialArena(0.85f,0.8f,0.72f,8);
	pieza(15,-0.15f,15,30,0.3f,30,texturaPiso);
	materialArena(0.87f,0.75f,0.65f,6);
	pieza(15,2.5f,0.5f,30,ALTURA_ARENA,1,texturaLadrillo);
	pieza(15,2.5f,29.5f,30,ALTURA_ARENA,1,texturaLadrillo);
	pieza(0.5f,2.5f,15,1,ALTURA_ARENA,28,texturaLadrillo);
	pieza(29.5f,2.5f,15,1,ALTURA_ARENA,28,texturaLadrillo);
	for(int i = 0; i < TOTAL_COLUMNAS; i++)
	{
		columna(columnas[i][0],columnas[i][1]);
	}

	/* plataforma a ras del piso y puerta decorativa de entrada */
	materialArena(0.95f,0.77f,0.43f,14);
	pieza(15,0.005f,5,7,0.01f,5,texturaPiso);
	materialArena(0.85f,0.72f,0.58f,12);
	pieza(15,1.75f,29.04f,4,3.5f,0.08f,texturaPuerta);

	antorcha(1.15f,8);
	antorcha(28.85f,8);
	antorcha(1.15f,22);
	antorcha(28.85f,22);
}
