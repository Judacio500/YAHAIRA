#ifndef ARQUEOLOGO_HISTORIA_H
#define ARQUEOLOGO_HISTORIA_H

typedef enum
{
	REPOSO,
	CAMINAR,
	CORRER,
	SALTAR,
	DISPARAR,
	COLOCAR
} animacionArqueologo;

void cargarTexturaA(void);
void liberarTexturaA(void);
void dibujarArqueologo(float x,float y,float z,float rotacion,float tiempo,animacionArqueologo animacion);
#endif
