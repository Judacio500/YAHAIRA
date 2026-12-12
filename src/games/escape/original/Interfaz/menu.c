#include "menu.h"

/* crea un boton con sus limites y su accion */
static BotonMenu boton(float x,float y,float w,float h,const char *texto,AccionMenu accion,int activo)
{
	return (BotonMenu){x,y,w,h,texto,accion,activo};
}

/* calcula los botones de cada pantalla en coordenadas de OpenGL */
int botonesMenu(PantallaMenu pantalla,int ancho,int alto,int pausa,BotonMenu b[4])
{
	if(ancho<=0 || alto<=0) return 0;
	if(pantalla==MENU_CINEMATICA)
	{
		float total=ancho<660 ? ancho*.96f : 640;
		float w=(total-18)/4, x=(ancho-total)/2, y=alto-98;
		if(w<=0 || y<0) return 0;
		b[0]=boton(x,y,w,34,"Reproducir (P)",ACCION_REPRODUCIR,pausa);
		b[1]=boton(x+w+6,y,w,34,"Pausar (P)",ACCION_PAUSAR,!pausa);
		b[2]=boton(x+2*(w+6),y,w,34,"Reiniciar (R)",ACCION_REINICIAR,1);
		b[3]=boton(x+3*(w+6),y,w,34,"Salir (L)",ACCION_SALIR_CINE,1);
		return 4;
	}
	float w=ancho<620 ? ancho*.92f : 580, x=(ancho-w)/2;
	float h=alto*.076f, paso=alto*.10f, y=alto*.53f;
	if(pantalla==MENU_PRINCIPAL)
	{
		b[0]=boton(x,y,w,h,"1. Iniciar cinematica e historia",ACCION_HISTORIA,1);
		b[1]=boton(x,y-paso,w,h,"2. Jugar partida directa",ACCION_JUGAR,1);
		b[2]=boton(x,y-2*paso,w,h,"3. Controles",ACCION_CONTROLES,1);
		b[3]=boton(x,y-3*paso,w,h,"4. Salir del juego",ACCION_SALIR,1);
		return 4;
	}
	if(pantalla==MENU_NIVELES)
	{
		b[0]=boton(x,y,w,h,"1. Nivel 0 - Pruebas porque Yahaira no sabe jugar",ACCION_NIVEL0,1);
		b[1]=boton(x,y-paso,w,h,"2. Nivel 1 - Facil",ACCION_NIVEL1,1);
		b[2]=boton(x,y-2*paso,w,h,"Volver al menu (L)",ACCION_VOLVER,1);
		return 3;
	}
	if(pantalla==MENU_CONTROLES)
	{
		b[0]=boton(x,alto*.12f,w,h,"Volver al menu (L)",ACCION_VOLVER,1);
		return 1;
	}
	return 0;
}

/* convierte las coordenadas del raton y comprueba el boton activo */
AccionMenu clicMenu(PantallaMenu pantalla,int ancho,int alto,int pausa,int x,int y)
{
	BotonMenu b[4];
	int n=botonesMenu(pantalla,ancho,alto,pausa,b);
	float altura=alto-y;
	for(int i=0;i<n;i++)
		if(b[i].activo && x>=b[i].x && x<=b[i].x+b[i].ancho && altura>=b[i].y && altura<=b[i].y+b[i].alto)
			return b[i].accion;
	return ACCION_NINGUNA;
}

/* conserva los accesos por teclado sin confundirlos con las respuestas */
AccionMenu teclaMenu(PantallaMenu pantalla,unsigned char tecla)
{
	if(tecla>='A' && tecla<='Z') tecla+='a'-'A';
	if(pantalla==MENU_PRINCIPAL)
	{
		if(tecla=='1') return ACCION_HISTORIA;
		if(tecla=='2') return ACCION_JUGAR;
		if(tecla=='3') return ACCION_CONTROLES;
		if(tecla=='4' || tecla==27) return ACCION_SALIR;
	}
	else if(pantalla==MENU_NIVELES)
	{
		if(tecla=='1') return ACCION_NIVEL0;
		if(tecla=='2') return ACCION_NIVEL1;
		if(tecla=='l' || tecla==27) return ACCION_VOLVER;
	}
	else if(pantalla==MENU_CONTROLES && (tecla=='l' || tecla==27)) return ACCION_VOLVER;
	return ACCION_NINGUNA;
}
