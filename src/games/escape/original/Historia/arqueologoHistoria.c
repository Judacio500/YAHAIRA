#include <GL/freeglut.h>
#include <math.h>
#include "arqueologoHistoria.h"
#include "../Graficos/graficos.h"

#define PI 3.14159265

static GLuint texturaTela;

void cargarTexturaA(void)
{
	if(!texturaTela) texturaTela=cargarTexturaGC(TEX_TELA);
}

void liberarTexturaA(void)
{
	glDeleteTextures(1, &texturaTela);
	texturaTela = 0;
}

//materiales
static void material(float r, float g, float b, float brillo)
{
	/* tela mate, piel con reflejo moderado, hebilla y arma metalicas */
	materialGC(r,g,b,.35f,brillo>=50?.70f:brillo>=15?.20f:.07f,brillo);
	glColor3f(r,g,b);
}

//cubo y textura
static void cubo(float ancho, float alto,float profundidad)
{
    glPushMatrix();
        glDisable(GL_TEXTURE_2D);
		glScalef(ancho, alto, profundidad);
		glutSolidCube(1.0);
    glPopMatrix();
}

//cubo con textura

static void cuboTextura(float ancho, float alto,float profundidad)
{
    GLfloat vertices[8][3] = {
        {-0.5f, -0.5f, -0.5f},
        { 0.5f, -0.5f, -0.5f},
        { 0.5f,  0.5f, -0.5f},
        {-0.5f,  0.5f, -0.5f},
        {-0.5f, -0.5f,  0.5f},
        { 0.5f, -0.5f,  0.5f},
        { 0.5f,  0.5f,  0.5f},
        {-0.5f,  0.5f,  0.5f}
    };

    int caras[6][4] = {
        {4, 5, 6, 7}, // Frente
        {1, 0, 3, 2}, // Atras
        {5, 1, 2, 6}, // Derecha
        {0, 4, 7, 3}, // Izquierda
        {7, 6, 2, 3}, // Arriba
        {0, 1, 5, 4}  // Abajo
    };

    GLfloat normales[6][3] = {
        { 0,  0,  1},
        { 0,  0, -1},
        { 1,  0,  0},
        {-1,  0,  0},
        { 0,  1,  0},
        { 0, -1,  0}
    };

    GLfloat uv[4][2] = {
        {0, 0},
        {1, 0},
        {1, 1},
        {0, 1}
    };

    glPushMatrix();
        glScalef(ancho, alto, profundidad);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texturaTela);

        glBegin(GL_QUADS);

        for(int i = 0; i < 6; i++)
        {
            glNormal3fv(normales[i]);

            for(int j = 0; j < 4; j++)
            {
                glTexCoord2fv(uv[j]);
                glVertex3fv(vertices[caras[i][j]]);
            }
        }

        glEnd();
        glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

//colocar pieza del personaje

static void pieza(float x, float y, float z,float ancho, float alto,float profundidad, int textura)
{
    glPushMatrix();
        glTranslatef(x, y, z);
        if(textura == 1)
        {
            cuboTextura(ancho, alto, profundidad);
        }
        else
        {
            cubo(ancho, alto, profundidad);
        }
    glPopMatrix();
}

//sombrero

static void sombrero(void)
{
    // Ala del sombrero
    material(0.35f, 0.22f, 0.12f, 8);

    pieza(0, 0.22f, 0,0.65f, 0.06f, 0.58f, 1);

    // Parte superior
    material(0.45f, 0.30f, 0.16f, 8);

    pieza(0, 0.34f, 0,0.42f, 0.22f, 0.38f, 1);

    // Banda
    material(0.16f, 0.10f, 0.06f, 12);

    pieza(0, 0.26f, 0,0.44f, 0.06f, 0.40f, 0);
}

//cabeza

static void cabeza(void)
{
    glPushMatrix();
        glTranslatef(0, 1.70f, 0);
        // Piel
        material(0.82f, 0.65f, 0.48f, 16);
        cubo(0.40f, 0.44f, 0.36f);
        // Nariz
        pieza(0, -0.015f, 0.20f,0.075f, 0.10f, 0.08f, 0);
        // Oreja izquierda
        pieza(-0.22f, 0, 0,0.07f, 0.12f, 0.10f, 0);
        // Oreja derecha
        pieza(0.22f, 0, 0,0.07f, 0.12f, 0.10f, 0);
        // Ojos
        material(0.95f, 0.95f, 0.90f, 20);
        pieza(-0.10f, 0.055f, 0.185f,0.10f, 0.055f, 0.025f, 0);
        pieza(0.10f, 0.055f, 0.185f,0.10f, 0.055f, 0.025f, 0);
        // Pupilas
        material(0.08f, 0.06f, 0.04f, 20);
        pieza(-0.10f, 0.055f, 0.20f,0.035f, 0.045f, 0.015f, 0);
        pieza(0.10f, 0.055f, 0.20f,0.035f, 0.045f, 0.015f, 0);
        // Cejas
        pieza(-0.10f, 0.11f, 0.19f,0.10f, 0.025f, 0.025f, 0);
        pieza(0.10f, 0.11f, 0.19f,0.10f, 0.025f, 0.025f, 0);
        // Boca
        material(0.35f, 0.19f, 0.13f, 5);
        pieza(0, -0.12f, 0.185f,0.14f, 0.025f, 0.025f, 0);
        sombrero();
    glPopMatrix();
}

//torso

static void torso(void)
{
    // Camisa
    material(0.76f, 0.67f, 0.48f, 6);

    pieza(0, 1.20f, 0,0.55f, 0.60f, 0.32f, 1);

    // Bolsillos de la camisa
    material(0.60f, 0.51f, 0.34f, 5);

    pieza(-0.15f, 1.33f, 0.17f,0.17f, 0.17f, 0.04f, 1);

    pieza(0.15f, 1.33f, 0.17f,0.17f, 0.17f, 0.04f, 1);

    // Cuello
    material(0.82f, 0.65f, 0.48f, 16);

    pieza(0, 1.49f, 0,0.17f, 0.12f, 0.17f, 0);

    // Cinturon
    material(0.25f, 0.15f, 0.08f, 18);

    pieza(0, 0.91f, 0,0.57f, 0.09f, 0.34f, 0);

    // Hebilla
    material(0.80f, 0.65f, 0.25f, 70);

    pieza(0, 0.91f, 0.185f, 0.12f, 0.07f, 0.05f, 0);

    // Mochila
    material(0.32f, 0.22f, 0.12f, 8);

    pieza(0, 1.20f, -0.26f,0.43f, 0.49f, 0.25f, 1);

    // Correas de la mochila
    pieza(-0.19f, 1.23f, 0.18f, 0.065f, 0.48f, 0.04f, 1);

    pieza(0.19f, 1.23f, 0.18f,0.065f, 0.48f, 0.04f, 1);
}

//accesorio de defensa
static void arma(void)
{
    material(0.22f, 0.23f, 0.24f, 65);
    pieza(0, -0.10f, 0, 0.12f, 0.32f, 0.12f, 0);
    material(0.10f, 0.10f, 0.10f, 25);
    pieza(0, -0.06f, -0.09f,0.09f, 0.12f, 0.15f, 0);
}

//brazos

static void brazo(float lado,float hombro, float codo)
{
    glPushMatrix();
        // Articulacion del hombro
        glTranslatef(lado * 0.37f, 1.42f, 0);
        glRotatef(hombro, 1, 0, 0);
        // Manga
        material(0.76f, 0.67f, 0.48f, 6);
        pieza(0, -0.15f, 0, 0.19f, 0.30f, 0.20f, 1);
        // Articulacion del codo
        glTranslatef(0, -0.30f, 0);
        glRotatef(codo, 1, 0, 0);
        // Antebrazo
        material(0.82f, 0.65f, 0.48f, 16);
        pieza(0, -0.13f, 0, 0.15f, 0.26f, 0.15f, 0);
        // Mano
        glTranslatef(0, -0.30f, 0);
        cubo(0.16f, 0.15f, 0.16f);
        if(lado > 0)
        {
            arma();
        }
    glPopMatrix();
}

//piernas

static void pierna(float lado, float cadera, float rodilla)
{
    glPushMatrix();
	    // Articulacion de la cadera
	    glTranslatef(lado * 0.15f, 0.88f, 0);
	    glRotatef(cadera, 1, 0, 0);
	    // Muslo
	    material(0.45f, 0.37f, 0.24f, 5);
	    pieza(0, -0.19f, 0, 0.24f, 0.38f, 0.25f, 1);
	    // Articulacion de la rodilla
	    glTranslatef(0, -0.38f, 0);
	    glRotatef(rodilla, 1, 0, 0);
	    // Pantorrilla
	    pieza(0, -0.18f, 0,0.20f, 0.36f, 0.22f, 1);
	    // Bota
	    material(0.25f, 0.16f, 0.09f, 20);
	    pieza(0, -0.41f, 0.06f,0.24f, 0.18f, 0.36f, 0);
    glPopMatrix();
}

//personaje completo y animaciones

void dibujarArqueologo(float x, float y, float z,float rotacion, float tiempo,animacionArqueologo animacion)
{
    float brazoIzq = 0;
    float brazoDer = 0;

    float piernaIzq = 0;
    float piernaDer = 0;

    float codoIzq = 0;
    float codoDer = 0;

    float rodillaIzq = 0;
    float rodillaDer = 0;

    float altura = 0;
    float inclinacion = 0;

    switch(animacion)
    {
        case REPOSO:

            brazoIzq = sinf(tiempo * 2) * 2;
            brazoDer = -brazoIzq;

            break;

        case CAMINAR:

            piernaIzq = sinf(tiempo * 6) * 25;
            piernaDer = -piernaIzq;

            brazoIzq = -piernaIzq;
            brazoDer = -piernaDer;

            rodillaIzq = fmaxf(0, -piernaIzq);
            rodillaDer = fmaxf(0, -piernaDer);

            break;

        case CORRER:

            piernaIzq = sinf(tiempo * 11) * 40;
            piernaDer = -piernaIzq;

            brazoIzq = -piernaIzq;
            brazoDer = -piernaDer;

            codoIzq = -55;
            codoDer = -55;

            rodillaIzq = fmaxf(0, -piernaIzq);
            rodillaDer = fmaxf(0, -piernaDer);

            inclinacion = 10;

            altura = fabsf(sinf(tiempo * 11))
                     * 0.08f;

            break;

        case SALTAR:
        {
            float t = fminf(fmaxf(tiempo / 0.9f, 0), 1);

            altura = 0.65f * 4 * t * (1 - t);

            piernaIzq = -30 * sinf(PI * t);
            piernaDer = piernaIzq;

            rodillaIzq = 50 * sinf(PI * t);
            rodillaDer = rodillaIzq;

            brazoIzq = -35 * sinf(PI * t);
            brazoDer = brazoIzq;

            break;
        }

        /* estira el brazo izquierdo para depositar el diamante */
        case COLOCAR:
            brazoIzq = -65.0f * sinf(PI * fminf(fmaxf(tiempo / 8.0f,0),1));
            codoIzq = -25.0f * sinf(PI * fminf(fmaxf(tiempo / 8.0f,0),1));
            break;

        case DISPARAR:
        {
            float t = fminf(fmaxf(tiempo / 0.3f, 0), 1);

            float retroceso = 12 * sinf(PI * t);

            brazoDer = -90 - retroceso;

            break;
        }
    }

    // Guardar estados de OpenGL
    glPushAttrib(GL_ENABLE_BIT |GL_LIGHTING_BIT |GL_TEXTURE_BIT |GL_CURRENT_BIT);
    glEnable(GL_NORMALIZE);
    glDisable(GL_COLOR_MATERIAL);
    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE, GL_MODULATE);

	    glPushMatrix();
		    // Posicion general
		    glTranslatef(x, y + altura, z);
		    // Rotacion general
		    glRotatef(rotacion, 0, 1, 0);
		    // Inclinacion al correr
		    glTranslatef(0, 0.88f, 0);
		    glRotatef(inclinacion, 1, 0, 0);
		    glTranslatef(0, -0.88f, 0);
		    // Dibujar todas las partes
		    torso();
		    cabeza();
		    brazo(-1, brazoIzq, codoIzq);
		    brazo(1, brazoDer, codoDer);
		    pierna(-1, piernaIzq, rodillaIzq);
		    pierna(1, piernaDer, rodillaDer);
	    glPopMatrix();

    glPopAttrib();
}
