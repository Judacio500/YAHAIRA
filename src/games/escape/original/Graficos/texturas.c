#include "texturas.h"
#include <stdint.h>
#include <stddef.h>

/* ruido determinista: no altera el generador de acertijos */
static int ruido(int x,int y)
{
	uint32_t n=(uint32_t)x*374761393u+(uint32_t)y*668265263u;
	n=(n^(n>>13))*1274126177u;
	return (int)((n^(n>>16))%31u)-15;
}

static unsigned char byteColor(int n)
{
	return (unsigned char)(n<0?0:n>255?255:n);
}

/* genera los mapas rgb sin archivos externos */
void generarTexturaGC(TipoTexturaGC tipo,unsigned char *imagen)
{
	for(int y=0;y<LADO_TEXTURA;y++)
	for(int x=0;x<LADO_TEXTURA;x++)
	{
		int n=ruido(x,y),r=0,g=0,b=0;
		int junta=0,borde=0;
		switch(tipo)
		{
			case TEX_MURO:
			{
				int px=(x+(y/32%2)*32)%64,py=y%32;
				junta=px<2||py<2; borde=px<5||py<5;
				int tono=ruido((x+(y/32%2)*32)/64,y/32)/2+n;
				r=junta?68:155+tono; g=junta?55:104+tono; b=junta?44:74+tono;
				if(!junta&&borde) { r+=14; g+=12; b+=9; }
				break;
			}
			case TEX_PISO:
				junta=x%64<2||y%64<2;
				r=junta?65:145+n; g=junta?55:125+n; b=junta?45:104+n;
				break;
			case TEX_MADERA:
				junta=x%32<2;
				n=n/3+ruido(x,0)/2+((x%7)==0?-16:0);
				r=junta?47:143+n; g=junta?31:92+n; b=junta?22:55+n;
				break;
			case TEX_PIEDRA:
				n=n/2+ruido(x/8,y/8)/2;
				r=192+n; g=181+n; b=164+n;
				break;
			case TEX_PASTO:
				n=n/2+ruido(x/4,y/4)/2;
				r=163+n; g=184+n; b=146+n;
				break;
			case TEX_TELA:
				r=g=b=232+((x+y)%2? -15:8)+n/4;
				if(x%16==0||y%16==0) r=g=b=192+n/4;
				break;
			default: break;
		}
		size_t i=(size_t)(y*LADO_TEXTURA+x)*3;
		imagen[i]=byteColor(r); imagen[i+1]=byteColor(g); imagen[i+2]=byteColor(b);
	}
}

/* promedio 2x2 para construir cada nivel de mipmap */
void reducirTexturaGC(const unsigned char *origen,unsigned char *destino,int lado)
{
	int mitad=lado/2;
	for(int y=0;y<mitad;y++)
	for(int x=0;x<mitad;x++)
	for(int c=0;c<3;c++)
	{
		int i=(2*y*lado+2*x)*3+c;
		destino[(y*mitad+x)*3+c]=(unsigned char)((origen[i]+origen[i+3]+origen[i+lado*3]+origen[i+lado*3+3]+2)/4);
	}
}
