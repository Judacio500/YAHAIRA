#include <stdio.h>
#include <math.h>
#include "graficos.h"

/* material explicito: la intensidad especular no es el exponente de brillo */
void materialGC(float r,float g,float b,float ambiente,float especular,float brillo)
{
	GLfloat a[]={r*ambiente,g*ambiente,b*ambiente,1};
	GLfloat d[]={r,g,b,1};
	GLfloat e[]={especular,especular,especular,1};
	GLfloat sinEmision[]={0,0,0,1};
	glDisable(GL_COLOR_MATERIAL);
	glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT,a);
	glMaterialfv(GL_FRONT_AND_BACK,GL_DIFFUSE,d);
	glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,e);
	glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,sinEmision);
	glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,brillo);
}

/* dos luces: global direccional (w=0) y puntual (w=1) */
void lucesGC(PerfilLuzGC perfil,float x,float y,float z)
{
	const GLfloat ambientes[][4]={{.42f,.37f,.32f,1},{.30f,.27f,.23f,1},{.38f,.34f,.30f,1},{.48f,.48f,.44f,1}};
	const GLfloat difusas[][4]={{.59f,.53f,.46f,1},{.78f,.67f,.56f,1},{.68f,.60f,.51f,1},{.78f,.78f,.70f,1}};
	const GLfloat puntos[][4]={{1,.85f,.65f,1},{.91f,.77f,.57f,1},{.94f,.81f,.65f,1},{.90f,.88f,.81f,1}};
	const GLfloat sinAmbiente[]={0,0,0,1},especular0[]={.30f,.28f,.25f,1};
	const GLfloat direccion[]={.4f,1,.6f,0},posicion[]={x,y,z,1};
	glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_LIGHT1);
	glLightModelfv(GL_LIGHT_MODEL_AMBIENT,ambientes[perfil]);
	glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,GL_FALSE);
	glLightfv(GL_LIGHT0,GL_AMBIENT,sinAmbiente);
	glLightfv(GL_LIGHT0,GL_DIFFUSE,difusas[perfil]);
	glLightfv(GL_LIGHT0,GL_SPECULAR,especular0);
	glLightfv(GL_LIGHT0,GL_POSITION,direccion);
	glLightfv(GL_LIGHT1,GL_AMBIENT,sinAmbiente);
	glLightfv(GL_LIGHT1,GL_DIFFUSE,puntos[perfil]);
	glLightfv(GL_LIGHT1,GL_SPECULAR,puntos[perfil]);
	glLightfv(GL_LIGHT1,GL_POSITION,posicion);
	glLightf(GL_LIGHT1,GL_SPOT_CUTOFF,180);
	glLightf(GL_LIGHT1,GL_CONSTANT_ATTENUATION,1);
	glLightf(GL_LIGHT1,GL_LINEAR_ATTENUATION,.06f);
	glLightf(GL_LIGHT1,GL_QUADRATIC_ATTENUATION,.008f);
}

/* estado comun de la geometria tridimensional */
void iniciarGraficosGC(PerfilLuzGC perfil)
{
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
	glEnable(GL_NORMALIZE);
	glShadeModel(GL_SMOOTH);
	glDisable(GL_CULL_FACE);
	glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
	glMatrixMode(GL_MODELVIEW); glLoadIdentity();
	lucesGC(perfil,0,2.6f,3);
	materialGC(.85f,.8f,.72f,.35f,.12f,8);
}

/* textura repetible con todos sus niveles de mipmap */
GLuint cargarTexturaGC(TipoTexturaGC tipo)
{
	unsigned char imagen[LADO_TEXTURA*LADO_TEXTURA*3],reducida[LADO_TEXTURA*LADO_TEXTURA*3/4];
	GLuint id=0;
	GLint anterior=0,alineacion=4;
	generarTexturaGC(tipo,imagen);
	glGetIntegerv(GL_TEXTURE_BINDING_2D,&anterior);
	glGetIntegerv(GL_UNPACK_ALIGNMENT,&alineacion);
	glGenTextures(1,&id);
	if(!id) return 0;
	glBindTexture(GL_TEXTURE_2D,id);
	glPixelStorei(GL_UNPACK_ALIGNMENT,1);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
	for(int lado=LADO_TEXTURA,nivel=0;lado>=1;lado/=2,nivel++)
	{
		glTexImage2D(GL_TEXTURE_2D,nivel,GL_RGB,lado,lado,0,GL_RGB,GL_UNSIGNED_BYTE,imagen);
		if(lado>1)
		{
			reducirTexturaGC(imagen,reducida,lado);
			for(int i=0;i<lado*lado*3/4;i++) imagen[i]=reducida[i];
		}
	}
	glPixelStorei(GL_UNPACK_ALIGNMENT,alineacion);
	glBindTexture(GL_TEXTURE_2D,(GLuint)anterior);
	return id;
}

/* UV en unidades del mundo: evita estirar la piedra en paredes largas */
void cuboTexturizadoGC(float ancho,float alto,float profundidad,GLuint textura,float escalaUV)
{
	const GLfloat vertices[8][3]={{-.5f,-.5f,-.5f},{.5f,-.5f,-.5f},{.5f,.5f,-.5f},{-.5f,.5f,-.5f},{-.5f,-.5f,.5f},{.5f,-.5f,.5f},{.5f,.5f,.5f},{-.5f,.5f,.5f}};
	const int caras[6][4]={{4,5,6,7},{1,0,3,2},{5,1,2,6},{0,4,7,3},{7,6,2,3},{0,1,5,4}};
	const GLfloat normales[6][3]={{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
	const GLfloat uv[4][2]={{0,0},{1,0},{1,1},{0,1}};
	const float u[]={ancho,ancho,profundidad,profundidad,ancho,ancho};
	const float v[]={alto,alto,alto,alto,profundidad,profundidad};
	glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
	glPushMatrix();
		glScalef(ancho,alto,profundidad);
		if(textura) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D,textura); }
		else glDisable(GL_TEXTURE_2D);
		glBegin(GL_QUADS);
		for(int i=0;i<6;i++)
		{
			glNormal3fv(normales[i]);
			for(int j=0;j<4;j++)
			{
				glTexCoord2f(uv[j][0]*u[i]*escalaUV,uv[j][1]*v[i]*escalaUV);
				glVertex3fv(vertices[caras[i][j]]);
			}
		}
		glEnd();
	glPopMatrix();
	glPopAttrib();
}

/* consulta el estado real del contexto, no solo las llamadas de inicializacion */
int verificarGraficosGC(const char *escena,GLuint textura)
{
	GLint doble=0,profundidad=0,anterior=0,ancho=0,ultimo=0,filtro=0;
	GLfloat p0[4],p1[4],a[4],d[4],e[4],brillo=0;
	glGetIntegerv(GL_DOUBLEBUFFER,&doble);
	glGetIntegerv(GL_DEPTH_BITS,&profundidad);
	glGetLightfv(GL_LIGHT0,GL_POSITION,p0); glGetLightfv(GL_LIGHT1,GL_POSITION,p1);
	glGetMaterialfv(GL_FRONT,GL_AMBIENT,a); glGetMaterialfv(GL_FRONT,GL_DIFFUSE,d);
	glGetMaterialfv(GL_FRONT,GL_SPECULAR,e); glGetMaterialfv(GL_FRONT,GL_SHININESS,&brillo);
	glGetIntegerv(GL_TEXTURE_BINDING_2D,&anterior);
	if(textura)
	{
		glBindTexture(GL_TEXTURE_2D,textura);
		glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&ancho);
		glGetTexLevelParameteriv(GL_TEXTURE_2D,7,GL_TEXTURE_WIDTH,&ultimo);
		glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,&filtro);
		glBindTexture(GL_TEXTURE_2D,(GLuint)anterior);
	}
	int luces=glIsEnabled(GL_LIGHTING)&&glIsEnabled(GL_LIGHT0)&&glIsEnabled(GL_LIGHT1)&&fabsf(p0[3])<.0001f&&fabsf(p1[3]-1)<.0001f;
	int material=a[0]>0&&d[0]>0&&e[0]>0&&brillo>0&&brillo<=128;
	int mapa=ancho==LADO_TEXTURA&&ultimo==1&&filtro==GL_LINEAR_MIPMAP_LINEAR;
	int normal=glIsEnabled(GL_NORMALIZE),z=profundidad>0&&glIsEnabled(GL_DEPTH_TEST);
	GLenum error=glGetError();
	fprintf(stderr,"[Graficos %s] luces direccional/puntual: %s; material: %s; textura/mipmaps: %s\n",escena,luces?"OK":"REVISAR",material?"OK":"REVISAR",mapa?"OK":"REVISAR");
	fprintf(stderr,"[Graficos %s] doble buffer: %s; profundidad: %d bits (%s); normalizacion: %s; GL error: 0x%x\n",escena,doble?"OK":"REVISAR",profundidad,z?"OK":"REVISAR",normal?"OK":"REVISAR",(unsigned)error);
	return luces&&material&&mapa&&normal&&z&&doble&&error==GL_NO_ERROR;
}
