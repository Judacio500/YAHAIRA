#include <stdio.h>
#include <math.h>
#include <GL/freeglut.h>
#include "caraHumana.h"
#include "../Graficos/graficos.h"

#define VERTICES 49
#ifndef RUTA_HUMANA
#define RUTA_HUMANA "client/assets/Modelos/coordenadasHumana.txt"
#endif
static float puntos[VERTICES][3];
static GLuint textura;
/* triangulos originales de Digrafo.c */
static const int triangulos[][3] = {
	{40,39,34},
	{34,41,40},
	{41,34,42},
	{34,42,33},
	{20,19,22},
	{19,22,18},
	{18,22,17},
	{22,17,21},
	{3,23,4},
	{23,4,24},
	{26,6,5},
	{24,4,25},
	{25,5,4},
	{6,7,26},
	{7,26,28},
	{28,26,27},
	{27,26,47},
	{27,30,29},
	{30,29,9},
	{29,8,9},
	{0,1,46},
	{1,2,46},
	{2,3,17},
	{3,17,21},
	{0,46,38},
	{38,46,44},
	{38,37,44},
	{37,36,44},
	{36,44,19},
	{44,19,18},
	{18,44,46},
	{18,46,17},
	{36,20,19},
	{36,35,20},
	{46,2,17},
	{20,22,12},
	{35,20,11},
	{20,11,12},
	{12,22,21},
	{12,21,13},
	{13,21,14},
	{21,14,3},
	{3,14,23},
	{23,14,24},
	{14,24,47},
	{47,14,15},
	{16,15,47},
	{16,45,47},
	{11,16,45},
	{45,39,11},
	{39,34,45},
	{39,35,11},
	{47,5,26},
	{47,25,24},
	{34,45,33},
	{45,33,47},
	{47,33,48},
	{48,47,27},
	{47,25,5},
	{33,48,32},
	{48,32,27},
	{27,32,31},
	{27,30,31},
	{30,31,43},
	{30,9,43},
	{31,43,10},
 };

/* carga las coordenadas y genera la textura original de piel */
int iniciarCaraHumana(void)
{
	FILE *f = fopen(RUTA_HUMANA,"r");
	char zona[40];
	if(!f) return 0;
	for(int i=0;i<VERTICES;i++)
	{
		if(fscanf(f,"%f %f %f %39s",&puntos[i][0],&puntos[i][1],&puntos[i][2],zona)!=4)
		{
			fclose(f);
			return 0;
		}
	}
	fclose(f);
	GLubyte imagen[64][64][3];
	for(int i=0;i<64;i++) for(int j=0;j<64;j++)
	{
		imagen[i][j][0] = i>44 ? 150 : i<19 ? 190 : 230;
		imagen[i][j][1] = i>44 ? 135 : i<19 ? 115 : 190;
		imagen[i][j][2] = i>44 ? 120 : i<19 ? 125 : 165;
	}
	glGenTextures(1,&textura);
	glBindTexture(GL_TEXTURE_2D,textura);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,64,64,0,GL_RGB,GL_UNSIGNED_BYTE,imagen);
	return 1;
}

/* desplazamientos originales de las cuatro expresiones humanas */
static void desplazamiento(int id,int expresion,float *x,float *y)
{
	*x=*y=0;
	if(expresion==2)
	{
		if(id==27 || id==30) { *x=-0.04f; *y=0.05f; }
		else if(id==41 || id==42 || id==45) *y=0.03f;
	}
	else if(expresion==3)
	{
		if(id==17 || id==21) { *x=0.02f; *y=-0.04f; }
		else if(id==26 || id==28 || id==29) *y=0.02f;
	}
	else if(expresion==4)
	{
		if(id==27 || id==30) { *x=0.01f; *y=-0.04f; }
		else if(id==17 || id==21) *y=0.03f;
	}
}

/* dibuja un iris circular sin alterar la camara */
static void disco(float x,float y,float z,float r)
{
	glBegin(GL_TRIANGLE_FAN);
		glVertex3f(x,y,z);
		for(int i=0;i<=32;i++)
		{
			float a=6.2831853f*i/32;
			glVertex3f(x+r*cosf(a),y+r*sinf(a),z);
		}
	glEnd();
}

/* interpola los vertices y recalcula normales de cada triangulo */
void dibujarCaraHumana(int origen,int destino,float mezcla,int estatua)
{
	if(!textura) return;
	mezcla=fminf(1,fmaxf(0,mezcla));
	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_POLYGON_BIT);
	glPushMatrix();
		glScalef(1.45f,1,1.5f);
		glTranslatef(0,-0.088f,0);
		glEnable(GL_NORMALIZE);
		glDisable(GL_CULL_FACE);
		materialGC(estatua?.62f:1,estatua?.58f:1,estatua?.52f:1,.4f,estatua?.09f:.18f,estatua?8:18);
		glColor3f(estatua?0.62f:1,estatua?0.58f:1,estatua?0.52f:1);
		if(!estatua) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D,textura); }
		else glDisable(GL_TEXTURE_2D);
		for(int lado=-1;lado<=1;lado+=2)
		{
			glBegin(GL_TRIANGLES);
			for(unsigned i=0;i<sizeof(triangulos)/sizeof(triangulos[0]);i++)
			{
				float v[3][3];
				for(int j=0;j<3;j++)
				{
					int id=triangulos[i][j]; float ax,ay,bx,by;
					desplazamiento(id,origen,&ax,&ay);
					desplazamiento(id,destino,&bx,&by);
					v[j][0]=lado*(puntos[id][0]+ax+(bx-ax)*mezcla);
					v[j][1]=puntos[id][1]+ay+(by-ay)*mezcla;
					v[j][2]=puntos[id][2];
				}
				float a[3],b[3];
				for(int k=0;k<3;k++) { a[k]=v[1][k]-v[0][k]; b[k]=v[2][k]-v[0][k]; }
				float nx=a[1]*b[2]-a[2]*b[1],ny=a[2]*b[0]-a[0]*b[2],nz=a[0]*b[1]-a[1]*b[0];
				float n=sqrtf(nx*nx+ny*ny+nz*nz);
				if(n>0.00001f) { if(nz<0) n=-n; glNormal3f(nx/n,ny/n,nz/n); }
				else glNormal3f(0,0,1);
				for(int j=0;j<3;j++)
				{
					/* solo los triangulos de los labios reciben el color rosa */
					float uv = 0.5f;
					if(i >= 4 && i <= 7)
					{
						uv = 0.85f;
					}
					else if((i >= 13 && i <= 15) || (i >= 17 && i <= 19))
					{
						uv = 0.15f;
					}
					glTexCoord2f(0.5f,uv);
					glVertex3f(v[j][0],v[j][1],v[j][2]);
				}
			}
			glEnd();
		}
		glDisable(GL_TEXTURE_2D);
		glDisable(GL_LIGHTING);
		for(int lado=-1;lado<=1;lado+=2)
		{
			float x=lado*0.26f;
			glColor3f(estatua?0.35f:0.94f,estatua?0.35f:0.9f,estatua?0.35f:0.84f);
			disco(x,0.21f,0.045f,0.07f);
			glColor3f(0.45f,0.25f,0.14f); disco(x,0.21f,0.06f,0.048f);
			glColor3f(0,0,0); disco(x,0.21f,0.063f,0.024f);
		}
	glPopMatrix();
	glPopAttrib();
}

/* libera la textura humana */
void liberarCaraHumana(void)
{
	if(textura) glDeleteTextures(1,&textura);
	textura=0;
}
