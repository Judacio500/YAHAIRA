#include <math.h>
#include <stdio.h>
#include <GL/freeglut.h>
#include <GL/glu.h>
#include "historia.h"
#include "../Graficos/graficos.h"
#include "caraHumana.h"
#include "arqueologoHistoria.h"
#include "../Arena/villanoArena.h"
#include "../Arena/arena.h"

#define PI_H 3.14159265f

static GLuint piedraHistoria,pisoHistoria,pastoHistoria,telaHistoria;

/* carga los dos recursos independientes de la historia */
int iniciarHistoria(void)
{
	int cara=iniciarCaraHumana();
	cargarTexturaA();
	piedraHistoria=cargarTexturaGC(TEX_PIEDRA);
	pisoHistoria=cargarTexturaGC(TEX_PISO);
	pastoHistoria=cargarTexturaGC(TEX_PASTO);
	telaHistoria=cargarTexturaGC(TEX_TELA);
	verificarGraficosGC("Historia piedra",piedraHistoria);
	verificarGraficosGC("Historia piso",pisoHistoria);
	verificarGraficosGC("Historia pasto",pastoHistoria);
	verificarGraficosGC("Historia tela",telaHistoria);
	return cara;
}

/* libera los recursos graficos antes de cerrar la ventana */
void liberarHistoria(void)
{
	liberarCaraHumana();
	liberarTexturaA();
	glDeleteTextures(1,&piedraHistoria);
	glDeleteTextures(1,&pisoHistoria);
	glDeleteTextures(1,&pastoHistoria);
	glDeleteTextures(1,&telaHistoria);
	piedraHistoria=pisoHistoria=pastoHistoria=telaHistoria=0;
}

/* limita una fraccion de interpolacion */
static float unidad(float t)
{
	return fminf(1,fmaxf(0,t));
}

/* interpola posiciones entre dos fotogramas clave */
static float mezcla(float a,float b,float t)
{
	return a+(b-a)*unidad(t);
}

/* cubo con transformaciones compuestas */
static void cubo(float x,float y,float z,float a,float h,float p,float r,float g,float b)
{
	materialArena(r,g,b,12);
	glPushMatrix();
		glTranslatef(x,y,z);
		glScalef(a,h,p);
		glutSolidCube(1);
	glPopMatrix();
}

/* texturiza piedra, piso y tela sin cambiar dimensiones ni posiciones */
static void cuboHistoria(float x,float y,float z,float a,float h,float p,float r,float g,float b,GLuint textura)
{
	materialArena(r,g,b,12);
	glPushMatrix();
		glTranslatef(x,y,z);
		cuboTexturizadoGC(a,h,p,textura,.5f);
	glPopMatrix();
}

/* diamante azul reutilizable en el laberinto y en el altar */
void dibujarDiamante(float x,float y,float z,float tiempo,float escala)
{
	glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
	glDisable(GL_TEXTURE_2D);
	materialArena(0.12f,0.72f,1,100);
	GLfloat emision[]={0.05f,0.23f,0.35f,1};
	glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,emision);
	glPushMatrix();
		glTranslatef(x,y,z);
		glRotatef(tiempo*70,0,1,0);
		glScalef(escala,escala*1.25f,escala);
		glutSolidOctahedron();
	glPopMatrix();
	glPopAttrib();
}

/* configura una toma interpolada de camara y dos fuentes de luz */
static void camara(int ancho,int alto,float x,float y,float z,float tx,float ty,float tz)
{
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluPerspective(52,(float)ancho/(alto>0?alto:1),0.08,100);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	gluLookAt(x,y,z,tx,ty,tz,0,1,0);
	float dx=x-tx,dy=y-ty,dz=z-tz;
	float d=fmaxf(.1f,sqrtf(dx*dx+dy*dy+dz*dz));
	glEnable(GL_DEPTH_TEST);
	lucesGC(LUZ_HISTORIA,tx+2.6f*dx/d,ty+2.6f*dy/d+.6f,tz+2.6f*dz/d);
	glDisable(GL_TEXTURE_2D);
}

/* limpia el fondo del recuerdo con el color del cielo */
static void cielo(void)
{
	glPushAttrib(GL_COLOR_BUFFER_BIT);
	glClearColor(0.37f,0.65f,0.87f,1);
	glClear(GL_COLOR_BUFFER_BIT);
	glPopAttrib();
}

/* sala del altar con columnas, suelo y pedestal */
static void templo(void)
{
	cuboHistoria(0,-0.15f,0,14,0.3f,16,0.66f,0.53f,0.40f,pisoHistoria);
	for(int i=-5;i<=5;i++)
	{
		cuboHistoria(i*1.25f,1.5f,-5,1.23f,3,0.5f,0.55f,0.42f,0.30f,piedraHistoria);
	}
	for(int lado=-1;lado<=1;lado+=2)
	{
		for(int i=0;i<3;i++)
		{
			cuboHistoria(lado*4.5f,1.65f,-3+i*3,0.9f,3.3f,0.9f,0.65f,0.51f,0.35f,piedraHistoria);
			cuboHistoria(lado*4.5f,0.2f,-3+i*3,1.2f,0.4f,1.2f,0.53f,0.39f,0.24f,piedraHistoria);
		}
	}
	cuboHistoria(0,0.45f,0,1.4f,0.9f,1.2f,0.53f,0.4f,0.25f,piedraHistoria);
	cuboHistoria(0,0.95f,0,1.7f,0.15f,1.5f,0.68f,0.54f,0.35f,piedraHistoria);
	cuboHistoria(0,0.6f,-3,2.2f,1.2f,1.5f,0.53f,0.47f,0.40f,piedraHistoria);
}

/* coloca la cara original humana o monstruosa en el mundo */
static void rostro(float x,float y,float z,float escala,int humano,int a,int b,float m,int estatua)
{
	glPushMatrix();
		glTranslatef(x,y,z);
		glScalef(escala,escala,escala);
		if(humano) dibujarCaraHumana(a,b,m,estatua);
		else dibujarRostroInterpolado(a,b,m);
	glPopMatrix();
}

/* siluetas de personas que participan en el recuerdo */
static void persona(float x,float z,float brazo,int hostil)
{
	float r=hostil?0.28f:0.55f,g=hostil?0.18f:0.43f,b=hostil?0.17f:0.31f;
	cuboHistoria(x,0.85f,z,0.40f,0.70f,0.25f,r,g,b,telaHistoria);
	for(int l=-1;l<=1;l+=2)
	{
		cuboHistoria(x+l*0.11f,0.27f,z,0.15f,0.54f,0.20f,r,g,b,telaHistoria);
		glPushMatrix();
			glTranslatef(x+l*0.26f,1.15f,z);
			glRotatef(l*brazo,0,0,1);
			cuboHistoria(0,-0.25f,0,0.13f,0.52f,0.15f,r,g,b,telaHistoria);
		glPopMatrix();
	}
	materialArena(0.75f,0.56f,0.39f,5);
	glPushMatrix(); glTranslatef(x,1.43f,z); glutSolidSphere(0.20f,16,12); glPopMatrix();
}

/* un corazon mediante la curva parametrica de 16 sin^3(t) */
static void corazon(float x,float y,float z,float tam)
{
	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
	glDisable(GL_LIGHTING);
	glColor3f(1,0.18f,0.35f);
	glBegin(GL_TRIANGLE_FAN);
		glVertex3f(x,y,z);
		for(int i=0;i<=64;i++)
		{
			float t=2*PI_H*i/64, s=sinf(t);
			glVertex3f(x+tam*s*s*s,y+tam*(13*cosf(t)-5*cosf(2*t)-2*cosf(3*t)-cosf(4*t))/16,z);
		}
	glEnd();
	glPopAttrib();
}

/* cuerdas que se cierran alrededor de la deidad */
static void cuerdas(float y,float avance)
{
	materialArena(0.52f,0.30f,0.13f,3);
	for(int i=0;i<3;i++)
	{
		glPushMatrix();
			glTranslatef(0,y-0.35f+i*0.28f,0);
			glRotatef(90,1,0,0);
			glutSolidTorus(0.045f,mezcla(1.7f,0.85f,avance),12,40);
		glPopMatrix();
	}
}

/* particulas de luz que se expanden desde el rostro */
static void particulas(float t)
{
	if(t<0) return;
	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
	glDisable(GL_LIGHTING);
	for(int i=0;i<64;i++)
	{
		float a=i*2.39996f, v=((i%13)-6)/6.0f;
		float radio=0.25f+t*(0.7f+(i%5)*0.17f);
		glColor3f(1,0.75f+0.02f*(i%10),0.4f+0.06f*(i%10));
		glPushMatrix();
			glTranslatef(cosf(a)*radio,2+v*radio,sinf(a)*radio);
			glutSolidSphere(fmaxf(0.02f,0.08f-t*0.012f),8,6);
		glPopMatrix();
	}
	glPopAttrib();
}

/* dibuja un rectangulo de pantalla */
static void rect(float x,float y,float a,float h)
{
	glBegin(GL_QUADS);
		glVertex2f(x,y); glVertex2f(x+a,y); glVertex2f(x+a,y+h); glVertex2f(x,y+h);
	glEnd();
}

/* centra texto ortografico con FreeGLUT */
static void textoCentrado(int ancho,float y,const char *s,void *fuente)
{
	int w=0;
	for(const char *p=s;*p;p++) w+=glutBitmapWidth(fuente,(unsigned char)*p);
	glRasterPos2f(fmaxf(8,(ancho-w)*0.5f),y);
	for(;*s;s++) glutBitmapCharacter(fuente,(unsigned char)*s);
}

/* subtitulos, contador de reproduccion y fundidos */
static void pantalla(int ancho,int alto,const char *titulo,const char *frase,float blanco,float negro,float t,int total)
{
	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
	glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
	glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
	glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0,ancho,0,alto);
	glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
	glColor4f(1,1,1,unidad(blanco)); rect(0,0,ancho,alto);
	glColor4f(0,0,0,unidad(negro)); rect(0,0,ancho,alto);
	glColor3f(0,0,0); rect(0,0,ancho,83); rect(0,alto-48,ancho,48);
	glColor3f(1,0.83f,0.54f); textoCentrado(ancho,alto-30,titulo,GLUT_BITMAP_HELVETICA_18);
	if(total==14 && t>=10)
	{
		glColor3f(0.35f,0.25f,0.15f); rect(ancho/2.0f-65,alto/2.0f-65,130,30);
		glColor3f(1,1,1); textoCentrado(ancho,alto/2.0f-55,"Regresar (L)",GLUT_BITMAP_HELVETICA_18);
		textoCentrado(ancho,alto/2.0f+35,"VICTORIA - WIN",GLUT_BITMAP_HELVETICA_18);
	}
	glColor3f(1,1,1); textoCentrado(ancho,48,frase,GLUT_BITMAP_HELVETICA_18);
	char reloj[100]; snprintf(reloj,sizeof(reloj),"%02d:%02d / %02d:%02d   |   P: pausa   R: repetir escena   L: regresar",(int)t/60,(int)t%60,total/60,total%60);
	textoCentrado(ancho,19,reloj,GLUT_BITMAP_HELVETICA_12);
	glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); glPopAttrib();
}

/* historia continua: comienza despues de los 12 segundos del derrumbe */
void dibujarHistoria(TramoCine tramo,float t,int ancho,int alto)
{
	const char *titulo="EL DIOS CAIDO", *frase="";
	float flash=0, negro=0;
	if(tramo==TRAMO_ARQUEOLOGO)
	{
		float m=unidad(t/12), z=mezcla(5.3f,1.45f,m);
		camara(ancho,alto,mezcla(4.8f,3.6f,m),2.8f,mezcla(7.6f,4.0f,m),0,1.45f,z*0.5f);
		templo(); rostro(0,2.5f,-3,1.45f,1,1,1,0,1);
		dibujarArqueologo(0,0,z,180,t,m<1?CAMINAR:REPOSO);
		dibujarDiamante(0.43f,1.05f,z-0.32f,t,0.23f);
		frase="El arqueologo ha encontrado el diamante perdido.";
	}
	else if(tramo==TRAMO_ALTAR)
	{
		float m=unidad((t-14)/8);
		camara(ancho,alto,mezcla(3.6f,1.0f,(t-14)/12),mezcla(2.8f,2.5f,(t-14)/12),4.0f,0,mezcla(1.0f,2.5f,(t-14)/12),mezcla(0,-3,(t-14)/12));
		templo(); rostro(0,2.5f,-3,1.45f,1,1,1,0,1);
		dibujarArqueologo(0,0,1.45f,180,t-14,COLOCAR);
		dibujarDiamante(mezcla(0.43f,0,m),mezcla(1.05f,1.23f,m),mezcla(1.13f,0,m),t,0.23f);
		if(t>22) particulas((t-22)*0.35f);
		frase=t<22?"Coloca el diamante en el pedestal.":"La estatua guarda la historia de una antigua deidad.";
		flash=unidad((t-25)/1);
	}
	else if(tramo==TRAMO_DESCENSO)
	{
		float m=unidad((t-26)/15), y=mezcla(5.7f,2.45f,m);
		camara(ancho,alto,mezcla(1.8f,0.4f,m),mezcla(4.3f,2.4f,m),8,0,y,0);
		cielo();
		lucesGC(LUZ_RECUERDO,0,4.0f,3.0f);
		cuboHistoria(0,-0.15f,0,15,0.3f,15,0.65f,0.86f,0.65f,pastoHistoria);
		rostro(0,y,0,1.4f,1,1,2,m,0);
		for(int i=0;i<6;i++) persona((i-2.5f)*1.15f,1.0f,45,0);
		frase="Hace mucho tiempo, una deidad descendio del cielo.";
		flash=1-unidad((t-26)/1.5f);
	}
	else if(tramo==TRAMO_AYUDA)
	{
		float m=unidad((t-43)/17);
		camara(ancho,alto,mezcla(-2.0f,2.0f,m),2.6f,7.5f,0,1.9f,0);
		cielo();
		lucesGC(LUZ_RECUERDO,0,4.0f,3.0f);
		cuboHistoria(0,-0.15f,0,15,0.3f,15,0.65f,0.86f,0.65f,pastoHistoria);
		rostro(0,2.5f,0,1.4f,1,2,2,0,0);
		for(int i=0;i<6;i++)
		{
			persona((i-2.5f)*1.15f,1,45+20*sinf(t+i),0);
			/* pequenos regalos que descienden hacia los humanos */
			float regalo=1.35f+1.5f*(1-fmodf(t*0.22f+i*0.13f,1));
			cubo((i-2.5f)*1.15f,regalo,1.35f,0.16f,0.16f,0.16f,0.95f,0.74f,0.24f);
			corazon((i-2.5f)*0.62f,1.8f+fmodf(t*0.32f+i*0.4f,1.6f),1.7f,0.18f);
		}
		frase=t<51?"Amaba a los humanos y los protegia.":"Les dio alimento, refugio y esperanza.";
	}
	else if(tramo==TRAMO_TRAICION)
	{
		float m=unidad((t-60)/10);
		camara(ancho,alto,mezcla(2.5f,0.5f,m),2.5f,7.5f,0,1.9f,0);
		cuboHistoria(0,-0.15f,0,15,0.3f,15,0.63f,0.56f,0.50f,pisoHistoria);
		rostro(0,2.3f,0,1.25f,1,2,4,m,0);
		for(int i=0;i<6;i++) persona((i-2.5f)*1.05f,mezcla(2.4f,0.95f,m),105,1);
		if(t>64) cuerdas(2.3f,unidad((t-64)/8));
		frase=t<69?"Pero el miedo se apodero de los humanos.":"Lo traicionaron, lo ataron y lo encerraron.";
	}
	else if(tramo==TRAMO_TRANSFORMACION)
	{
		float m=unidad((t-78)/17), cambio=unidad((t-84)/5);
		/* orbita completa cuando aparece el monstruo: perfil, nuca y frente */
		if(t>=86.5f)
		{
			float giro=0.13f+6.2831853f*unidad((t-86.5f)/8.5f);
			float radio=mezcla(6.4f,4.8f,unidad((t-86.5f)/8.5f));
			camara(ancho,alto,radio*sinf(giro),2.65f,radio*cosf(giro),0,2.3f,-0.12f);
		}
		else camara(ancho,alto,mezcla(1.8f,0,m),2.4f,mezcla(7.5f,5,m),0,2.2f,0);
		cuboHistoria(0,-0.15f,0,14,0.3f,15,0.59f,0.48f,0.42f,pisoHistoria);
		if(cambio<0.5f) rostro(0,2.3f,0,1.25f,1,4,3,unidad(cambio*2),0);
		else rostro(0,2.3f,0,1.25f,0,4,3,unidad((cambio-0.5f)*2),0);
		if(t<90) cuerdas(2.3f,1);
		else particulas((t-90)*0.4f);
		flash= fmaxf(0,1-fabsf(cambio-0.5f)*8);
		frase=t<87?"Su tristeza se convirtio en rabia.":"La maldicion transformo al dios en el monstruo.";
	}
	else
	{
		float m=unidad((t-95)/13);
		camara(ancho,alto,mezcla(4.5f,0,m),2.7f,mezcla(7.2f,6.0f,m),0,1.5f,-1.5f);
		templo(); dibujarDiamante(0,1.23f,0,t,0.23f);
		dibujarArqueologo(0,0,3.2f,180,t,REPOSO);
		rostro(0,2.0f+0.12f*sinf(t*3),-2.2f,1.25f,0,2,3,m,0);
		frase=t<102?"El diamante puede romper la maldicion.":"Arqueologo: ha llegado la hora de liberarlo.";
		negro=unidad((t-106)/2);
	}
	pantalla(ancho,alto,titulo,frase,flash,negro,t+12,120);
}

/* victoria: el monstruo recupera su rostro y se libera en luz */
void dibujarVictoria(float t,int ancho,int alto)
{
	float m=unidad(t/6), cambio=unidad((t-2)/4);
	camara(ancho,alto,mezcla(2,0,m),2.3f,mezcla(6.5f,5.4f,m),0,2,0);
	cuboHistoria(0,-0.15f,0,14,0.3f,14,0.73f,0.60f,0.47f,pisoHistoria);
	if(t<8)
	{
		if(cambio<0.5f) rostro(0,2,0,1.3f,0,3,4,cambio*2,0);
		else rostro(0,2,0,1.3f,1,4,2,(cambio-0.5f)*2,0);
	}
	if(t>=8) particulas(t-8);
	float flash=fmaxf(fmaxf(0,1-fabsf(cambio-0.5f)*8),fmaxf(0,1-fabsf(t-8)*2));
	const char *titulo=t>=10?"VICTORIA / WIN":"LA MALDICION TERMINA";
	const char *frase=t>=10?"Ganaste! Liberaste al dios caido.":t<5?"El monstruo deja de luchar.":"Su verdadero rostro regresa.";
	pantalla(ancho,alto,titulo,frase,flash,unidad((t-10)/2),t,14);
}
