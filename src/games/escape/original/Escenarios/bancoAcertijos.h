#ifndef BANCO_ACERTIJOS_H
#define BANCO_ACERTIJOS_H

typedef struct
{
	const char *pregunta;
	const char *opciones[3];
	int correcta;
} Pregunta;

const Pregunta *siguientePregunta(void);

#endif
