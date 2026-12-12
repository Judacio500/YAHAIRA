#ifndef TEXTURAS_GC_H
#define TEXTURAS_GC_H

#define LADO_TEXTURA 128

typedef enum
{
	TEX_MURO, TEX_PISO, TEX_MADERA, TEX_PIEDRA, TEX_PASTO, TEX_TELA,
	TOTAL_TEXTURAS_GC
} TipoTexturaGC;

void generarTexturaGC(TipoTexturaGC tipo,unsigned char *imagen);
void reducirTexturaGC(const unsigned char *origen,unsigned char *destino,int lado);

#endif
