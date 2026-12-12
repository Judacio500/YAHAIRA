/* Rendering routines adapted from Escenarios/main.c. */

void material(float r,float g,float b,float brillo)
{
	materialGC(r,g,b,.35f,brillo>=40?.62f:brillo>=20?.25f:.09f,brillo);
}

void cuboTextura(float ancho,float alto,float profundidad,GLuint textura)
{
	cuboTexturizadoGC(ancho,alto,profundidad,textura,1.0f/3.0f);
}

void pieza(float x,float y,float z,float ancho,float alto,float profundidad)
{
	glPushMatrix();
		glTranslatef(x,y,z);
		glScalef(ancho,alto,profundidad);
		glutSolidCube(1);
	glPopMatrix();
}

void dibujarLaberinto(void)
{
	for(int i = 0; i < laberinto.filas; i++)
	{
		for(int j = 0; j < laberinto.columnas; j++)
		{
			int celda = laberinto.mapa[i][j];
			float x = centroCelda(j), z = centroCelda(i);

			glPushMatrix();
				glTranslatef(x,0,z);
				if(celda == PARED)
				{
					material(1,0.95f,0.85f,5);
					glTranslatef(0,ALTURA/2,0);
					cuboTextura(TAM_CELDA,ALTURA,TAM_CELDA,texturaLadrillo);
				}
				else
				{
					material(0.9f,0.85f,0.75f,4);
					glPushMatrix();
						glTranslatef(0,-0.05f,0);
						cuboTextura(TAM_CELDA,0.1f,TAM_CELDA,texturaPiso);
					glPopMatrix();
					glPushMatrix();
						glTranslatef(0,ALTURA+0.05f,0);
						cuboTextura(TAM_CELDA,0.1f,TAM_CELDA,texturaPiso);
					glPopMatrix();

					/* cada acertijo es una puerta que bloquea todo el pasillo */
					if(celda >= PREGUNTA && celda <= ALTAR)
					{
						if(acertijoResuelto(celda))
						{
							material(0.25f,0.8f,0.35f,12);
							pieza(0,0.035f,0,2.5f,0.07f,2.5f);
						}
						else
						{
							material(0.95f,0.83f,0.68f,12);
							glPushMatrix();
								glTranslatef(0,ALTURA/2,0);
								cuboTextura(2.98f,ALTURA,2.98f,texturaPuerta);
							glPopMatrix();
							/* placas doradas en los cuatro lados de la puerta */
							material(1,0.72f,0.13f,50);
							for(int k = -1; k <= 1; k += 2)
							{
								pieza(k*1.51f,1.45f,0,0.06f,0.8f,0.8f);
								pieza(0,1.45f,k*1.51f,0.8f,0.8f,0.06f);
							}
						}
					}
					if(celda == RELIQUIA)
					{
						material(1,0.75f,0.1f,80);
						glPushMatrix();
							glTranslatef(0,0.75f+0.1f*sinf(tiempo*3),0);
							glRotatef(tiempo*65,0,1,0);
							glutSolidOctahedron();
						glPopMatrix();
					}
					if(celda == SALIDA)
					{
						if(salidaAbierta())
						{
							material(0.15f,0.85f,0.3f,20);
							pieza(0,0.035f,0,2.4f,0.07f,2.4f);
							if(!diamanteObtenido) dibujarDiamante(0,1.25f+0.08f*sinf(tiempo*3),0,tiempo,0.42f);
						}
						else
						{
							material(0.75f,0.59f,0.44f,12);
							glPushMatrix();
								glTranslatef(0,1.5f,0);
								cuboTextura(2.98f,3,2.98f,texturaPuerta);
							glPopMatrix();
						}
					}
				}
			glPopMatrix();
		}
	}
}

void dibujarVillano(void)
{
	float distanciaX = laberinto.jugadorX-laberinto.villanoX;
	float distanciaZ = laberinto.jugadorZ-laberinto.villanoZ;
	float rotacion = atan2f(distanciaX,distanciaZ)*180/PI;

	glPushMatrix();
		glTranslatef(laberinto.villanoX,1.3f+0.12f*sinf(tiempo*5),laberinto.villanoZ);
		glRotatef(rotacion+20.0f*sinf(tiempo*2.0f),0,1,0);
		if(rostroCargado)
		{
			glScalef(0.85f,0.85f,0.85f);
			dibujarRostroArena(3,0.55f);
			glPopMatrix();
			return;
		}
		material(0.45f,0.13f,0.10f,25);
		glutSolidSphere(0.66,20,16);
		material(1,0.32f,0.12f,40);
		for(int i = -1; i <= 1; i += 2)
		{
			glPushMatrix();
				glTranslatef(i*0.25f,0.17f,0.58f);
				glutSolidSphere(0.13,12,10);
			glPopMatrix();
		}
		material(0.06f,0.02f,0.02f,3);
		pieza(0,-0.25f,0.57f,0.52f,0.23f,0.14f);
	glPopMatrix();
}

void texto(float x,float y,const char *cadena)
{
	glRasterPos2f(x,y);
	for(int i = 0; cadena[i] != '\0'; i++)
	{
		glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18,cadena[i]);
	}
}

void rectangulo(float x,float y,float ancho,float alto)
{
	glBegin(GL_QUADS);
		glVertex2f(x,y);
		glVertex2f(x+ancho,y);
		glVertex2f(x+ancho,y+alto);
		glVertex2f(x,y+alto);
	glEnd();
}

void dibujarMapa(void)
{
	float tamCelda = fminf(laberinto.nivel == 0 ? 24.0f : 18.0f,fminf((anchoVentana-30.0f)/laberinto.columnas,(altoVentana-120.0f)/laberinto.filas));
	float x = anchoVentana-laberinto.columnas*tamCelda-15;
	float y = altoVentana-laberinto.filas*tamCelda-45;

	glColor3f(0.07f,0.05f,0.04f);
	rectangulo(x-4,y-4,laberinto.columnas*tamCelda+8,laberinto.filas*tamCelda+8);

	for(int i = 0; i < laberinto.filas; i++)
	{
		for(int j = 0; j < laberinto.columnas; j++)
		{
			int celda = laberinto.mapa[i][j];
			if(celda == PARED)
			{
				glColor3f(0.38f,0.24f,0.15f);
			}
			else if(celda == SALIDA)
			{
				glColor3f(0.2f,0.5f,0.9f);
			}
			else if(celda == RELIQUIA)
			{
				glColor3f(0.7f,0.4f,0.85f);
			}
			else if(celda >= PREGUNTA && celda <= ALTAR)
			{
				if(acertijoResuelto(celda))
				{
					glColor3f(0.2f,0.65f,0.3f);
				}
				else
				{
					glColor3f(0.95f,0.65f,0.12f);
				}
			}
			else
			{
				glColor3f(0.83f,0.76f,0.65f);
			}
			rectangulo(x+j*tamCelda,y+(laberinto.filas-1-i)*tamCelda,tamCelda-1,tamCelda-1);
		}
	}

	float posJugadorX = x+laberinto.jugadorX/TAM_CELDA*tamCelda;
	float posJugadorY = y+laberinto.filas*tamCelda-laberinto.jugadorZ/TAM_CELDA*tamCelda;
	float radianes = angulo*PI/180;
	glColor3f(0.1f,0.8f,0.3f);
	glBegin(GL_TRIANGLES);
		glVertex2f(posJugadorX+sinf(radianes)*tamCelda*0.45f,posJugadorY-cosf(radianes)*tamCelda*0.45f);
		glVertex2f(posJugadorX+sinf(radianes+2.5f)*tamCelda*0.4f,posJugadorY-cosf(radianes+2.5f)*tamCelda*0.4f);
		glVertex2f(posJugadorX+sinf(radianes-2.5f)*tamCelda*0.4f,posJugadorY-cosf(radianes-2.5f)*tamCelda*0.4f);
	glEnd();
	glColor3f(1,0.12f,0.1f);
	rectangulo(x+laberinto.villanoX/TAM_CELDA*tamCelda-3,y+laberinto.filas*tamCelda-laberinto.villanoZ/TAM_CELDA*tamCelda-3,6,6);
}

static void dibujarJugador(void)
{
	glPushMatrix();
		glTranslatef(laberinto.jugadorX,0,laberinto.jugadorZ);
		glScalef(ESCALA_ARQUEOLOGO,ESCALA_ARQUEOLOGO,ESCALA_ARQUEOLOGO);
		dibujarArqueologo(0,0,0,rotacionArqueologo,arqueologoCamina ? tiempoPaso : tiempo,arqueologoCamina ? CAMINAR : REPOSO);
	glPopMatrix();
}
