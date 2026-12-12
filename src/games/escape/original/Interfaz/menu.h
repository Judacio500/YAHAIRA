#ifndef MENU_H
#define MENU_H

typedef enum
{
	MENU_PRINCIPAL, MENU_NIVELES, MENU_CONTROLES, MENU_CINEMATICA
} PantallaMenu;

typedef enum
{
	ACCION_NINGUNA, ACCION_HISTORIA, ACCION_JUGAR, ACCION_CONTROLES,
	ACCION_SALIR, ACCION_NIVEL0, ACCION_NIVEL1, ACCION_VOLVER,
	ACCION_REPRODUCIR, ACCION_PAUSAR, ACCION_REINICIAR, ACCION_SALIR_CINE
} AccionMenu;

typedef struct
{
	float x,y,ancho,alto;
	const char *texto;
	AccionMenu accion;
	int activo;
} BotonMenu;

/* la misma geometria sirve para dibujar y detectar clics */
int botonesMenu(PantallaMenu pantalla,int ancho,int alto,int pausa,BotonMenu botones[4]);
AccionMenu clicMenu(PantallaMenu pantalla,int ancho,int alto,int pausa,int x,int y);
AccionMenu teclaMenu(PantallaMenu pantalla,unsigned char tecla);
void dibujarMenu(PantallaMenu pantalla,int ancho,int alto,const char *mensaje);
void dibujarControlesCine(int ancho,int alto,int pausa);
#endif
