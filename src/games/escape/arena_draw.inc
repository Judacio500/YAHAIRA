/* Rendering routines adapted from Arena/main.c. */

static void esfera(float x,float y,float z,float ancho,float alto,float profundidad)
{
	glPushMatrix();
		glTranslatef(x,y,z);
		glScalef(ancho,alto,profundidad);
		glutSolidSphere(1,20,16);
	glPopMatrix();
}

static void dibujarVillanoCombate(void)
{
	float x = combate.jugadorX-combate.villanoX;
	float z = combate.jugadorZ-combate.villanoZ;
	float angulo = atan2f(x,z)*180/PI;
	/* el rostro se enoja al lanzar una esfera y vuelve a su expresion normal */
	float mezcla = fmaxf(0,1-(INTERVALO_ESFERA-combate.tiempoAtaque)/0.7f);
	if(combate.tiempo < INTERVALO_ESFERA)
	{
		mezcla = 0;
	}
	int expresion = fase == ESCAPE_LOST ? 2 : (combate.vidaVillano <= 20 ? 4 : 3);
	if(expresion != 3)
	{
		mezcla = 1;
	}

	glPushMatrix();
		glTranslatef(combate.villanoX,combate.villanoY,combate.villanoZ);
		glRotatef(angulo,0,1,0);
		dibujarRostroArena(expresion,mezcla);
	glPopMatrix();
}

static void dibujarProyectiles(void)
{
	Proyectil *aux = combate.proyectiles;
	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
		glDisable(GL_LIGHTING);
		glDisable(GL_TEXTURE_2D);
		while(aux != NULL)
		{
			float radio = aux->enemigo ? RADIO_ESFERA : 0.08f;
			if(aux->enemigo)
			{
				glColor3f(1,0.22f,0.05f);
			}
			else
			{
				glColor3f(1,0.8f,0.2f);
			}
			esfera(aux->x,aux->y,aux->z,radio,radio,radio);
			aux = aux->siguiente;
		}
	glPopAttrib();
}

static void barraVida(float x,float y,float ancho,int vida,float r,float g,float b)
{
	glColor3f(0.18f,0.15f,0.13f);
	rectangulo(x,y,ancho,15);
	glColor3f(r,g,b);
	rectangulo(x,y,ancho*vida/VIDA_MAXIMA,15);
}
