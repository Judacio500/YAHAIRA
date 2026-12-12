#include "Rostro.h"
#include <math.h>

NODO mallaFacial[CAPACIDAD];
int totalNodos = 0;
int estadoExpresion = 1; //default rostro serio

// se pasó como una variable global devido a que la función display no puede llamarla en los parámetros
int conexiones[][3] = {
  //oreja
	{34, 39, 40},
	{40, 41, 34},
	{42, 34, 41},
	{34, 42, 33},

	//cejas
	{22, 19, 20},
	{19, 22, 18},
	{18, 22, 17},
	{21, 17, 22},

	//nariz
	{3, 23, 4},
	{24, 4, 23},
	{26, 6, 5},
	{25, 4, 24},
	{25, 5, 4},

	//labio superior
	//{6, 7, 26}, {7, 26, 28}, {28, 26, 27}, {27, 26, 47},
	{27, 26, 47},
	{26, 27, 53},
	{26, 53, 54},
	{26, 54, 28},
	{26, 28, 49},
	{6, 26, 7},
	{49, 7, 26},


	//labio inferior
	//{27, 30, 29}, {30, 29, 9}, {29, 8, 9},
	{9, 29, 30},
	{27, 30, 52},
	{30, 51, 52},
	{30, 29, 51},
	{29, 9, 50},
	{9, 8, 50},

	// relleno triangulos por arriba de las cejas
	{46, 1, 0},
	{46, 2, 1},
	{17, 3, 2},
	{3, 17, 21},
	{38, 46, 0},
	{44, 46, 38},
	{38, 37, 44},
	{37, 36, 44},
	{19, 44, 36},
	{44, 19, 18},
	{46, 44, 18},
	{17, 46, 18},
	{36, 20, 19},
	{36, 35, 20},
	{17, 2, 46},
	{12, 22, 20},

	//relleno triangulos de los ojos y de la nariz
	{11, 20, 35},
	{20, 11, 12},
	{21, 22, 12},
	{13, 21, 12},
	{14, 21, 13},
	{21, 14, 3},
	{3, 14, 23},
	{23, 14, 24},
	{47, 24, 14},
	{47, 14, 15},
	{47, 15, 16},
	{16, 45, 47},
	{45, 16, 11},
	{11, 39, 45},
	{39, 34, 45},
	{11, 35, 39},
	{26, 5, 47},
	{47, 25, 24},

	//relleno triangulos debajo de la nariz y labios superiores
	{33, 45, 34},
	{45, 33, 47},
	{47, 33, 48},
	{27, 47, 48},
	{5, 25, 47},

	//relleno triangulos por debajo del labio inferior
	{32, 48, 33},
	{48, 32, 27},
	{27, 32, 31},
	{31, 30, 27},
	{30, 31, 43},
	{43, 9, 30},
	{10, 43, 31},

	//colmillos
	{7, 49, 8},
	{49, 50, 8} ,
	{29, 50, 49},
	{49, 28, 29},
	{29, 28, 54},
	{54, 51, 29},
	{54, 53, 51},
	{52, 53, 27},
	{51, 53, 52},

	/* cierre posterior: anillo lateral y superficie de la nuca */
	{55, 38, 0},
	{55, 56, 38},
	{56, 37, 38},
	{56, 57, 37},
	{57, 36, 37},
	{57, 58, 36},
	{58, 35, 36},
	{58, 59, 35},
	{59, 39, 35},
	{59, 60, 39},
	{60, 40, 39},
	{60, 61, 40},
	{61, 41, 40},
	{61, 62, 41},
	{62, 42, 41},
	{62, 63, 42},
	{63, 33, 42},
	{63, 64, 33},
	{64, 32, 33},
	{64, 65, 32},
	{65, 31, 32},
	{65, 66, 31},
	{66, 10, 31},
	{66, 67, 10},
	{68, 56, 55},
	{68, 57, 56},
	{68, 58, 57},
	{68, 59, 58},
	{68, 60, 59},
	{68, 61, 60},
	{68, 62, 61},
	{68, 63, 62},
	{68, 64, 63},
	{68, 65, 64},
	{68, 66, 65},
	{68, 67, 66},

	/* cierre de la cuenca: conserva el ojo como elemento visual */
	{69, 12, 11},
	{69, 13, 12},
	{69, 14, 13},
	{69, 15, 14},
	{69, 16, 15},
	{69, 11, 16}
};

int totalConexiones = sizeof(conexiones) / sizeof(conexiones[0]);


/*
LECTURA DE ARCHIVO

≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼

*/

int lecturaArchivo(NODO *catalogo, int *total)
{
	FILE *archivo;
	char linea[100];
	int i = 0;

	archivo = fopen("client/assets/Modelos/coordenadas.txt", "r");

	if(archivo == NULL)
	{
		fprintf(stderr,"\nError de apertura del archivo. \n\n");
		return 0;
	}
	else
	{

		while(i < CAPACIDAD && fgets(linea,sizeof(linea), archivo) != NULL)
		{
			float temp_x, temp_y, temp_z; //se agrega profundidad
			char temp_zona[40]; // variable temporal para guardar la zona

			if(sscanf(linea, "%f %f %f %39s", &temp_x, &temp_y, &temp_z, temp_zona) == 4)
			{
				catalogo[i].key = i;
				catalogo[i].coordenada.x = temp_x;
				catalogo[i].coordenada.y = temp_y;
				catalogo[i].coordenada.z = temp_z;
				catalogo[i].aristas = NULL;
				strcpy(catalogo[i].nombreAnatomico, temp_zona);

				i++;
			}
		}
		fclose(archivo);
		*total = i; // guardamos el total de los nodos leidos

		// Imprimir nodos del lado izquierdo
		// % -( significa hacia la izquierda) 4 (ancho de la columna la reserva de espacios)s
		fprintf(stderr,"NODOS LADO IZQUIERDO\n");
		fprintf(stderr,"%-4s  %-15s  %-8s  %-8s\n", "ID", "Zona", "X", "Y");


		for(int j = 0; j < *total;  j++)
		{
			fprintf(stderr,"%-4d  %-15s  %-8.3f  %-8.3f\n",
			catalogo[j].key,
			catalogo[j].nombreAnatomico,
			catalogo[j].coordenada.x,
			catalogo[j].coordenada.y);
		}

		// imprimir lado derecho
		int idDerecho = *total; // para empezar donde termino el izquierdo
		fprintf(stderr,"NODOS LADO DERECHO\n");
		for(int j = 0; j < *total; j ++)
		{
			if(catalogo[j].coordenada.x != 0.0f) // Ignoramos el centro
		 {
            fprintf(stderr,"%-4d  %-15s  %-8.3f  %-8.3f\n",
			idDerecho,
			catalogo[j].nombreAnatomico,
			catalogo[j].coordenada.x * -1.0f, // Reflejamos la X
			catalogo[j].coordenada.y);
			idDerecho++;
			}
		}

		// imprimimos menú
		fprintf(stderr,"\n\nPRESIONA ESTAS TECLAS EN LA VENTANA GRAFICA:\n");
		fprintf(stderr,"  [1] Rostro serio (default)\n");
		fprintf(stderr,"  [2] Rostro feliz\n");
		fprintf(stderr,"  [3] Rostro enojado\n");
		fprintf(stderr,"  [4] Rostro triste\n");
		fprintf(stderr,"  [4] Rostro triste\n");
		fprintf(stderr,"  [5] Mostrar/Ocultar Mallado\n");
		fprintf(stderr,"  [6] Mostrar/Ocultar Numeros\n");
		fprintf(stderr,"  [Q] o [ESC] Salir\n");

		fprintf(stderr,"\n\nTECLAS DE ROTACION:\n");
		fprintf(stderr,"  [GLUT_KEY_UP] o [GLUT_KEY_DOWN] X\n");
		fprintf(stderr,"  [GLUT_KEY_RIGHT] o [GLUT_KEY_LEFT] Y\n");
		fprintf(stderr,"  [A] o [B] Z\n");

		fprintf(stderr,"\n\nTECLAS DE TRASLACION:\n");
		fprintf(stderr,"  [C] o [D] X\n");
		fprintf(stderr,"  [E] o [F] Y\n");
		fprintf(stderr,"  [G] o [H] Z\n");

		fprintf(stderr,"\n\nTECLAS DE ESCALACION:\n");
		fprintf(stderr,"  [I] AUMENTAR\n");
		fprintf(stderr,"  [J] DISMINUIR\n");

		fprintf(stderr,"\n\nTECLAS DE RESTAURACION:\n");
		fprintf(stderr,"  [K] RESTAURAR ESTADOS\n");

	}
	return 1;
}


/*

CAPA 3: TRASLACIÓN
≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼ ≽^•⩊•^≼

*/

/*
FÓRMULA DEL PRINCIPIO DE LA TRASLACIÓN

	P nuevo = P original + T

	mi mallado original es inmutable para cambiar las expresiones no modifico los datos originales
	entonces le sumamos un desplazamiento temporal (tx y ty) antes de pintar en la pantalla
	cuando el rostro se regresa al default tx  y ty regresan a 0.0


*/


void obtenerTraslacion(int id, float *tx, float *ty, float *tz)
{
	// Por defecto, nadie se mueve (Rostro Serio)
	*tx = 0.0f;
	*ty = 0.0f;
	*tz = 0.0f;

	if (estadoExpresion == 2) //rostro feliz
	{
		// Centro superior de la boca
		if (id == 26) {
			*tx = -0.008f;
			*ty =  0.025f;
			*tz =  0.004f;
		}
		// Comisura externa
		else if (id == 27) {
			*tx = -0.205f;
			*ty =  0.245f;
			*tz =  0.004f;
		}
		// Tramo lateral de la sonrisa
		else if (id == 28) {
			*tx = -0.165f;
			*ty =  0.185f;
			*tz =  0.004f;
		}
		// Labio inferior
		else if (id == 29) {
			*tx = -0.030f;
			*ty = -0.045f;
			*tz =  0.004f;
		}
		// Dientes
		else if (id >= 23 && id <= 25) {
			*tx = -0.020f;
			*ty =  0.035f;
			*tz =  0.012f;
		}
		else if (id >= 26 && id <= 28) {
			*tx = -0.035f;
			*ty =  0.015f;
			*tz =  0.012f;
		}
		// Pómulos mejillas
		else if (id == 41 || id == 42 || id == 45) {
			*tx = -0.015f;
			*ty =  0.035f;
		}
	}
	else if (estadoExpresion == 3) // rostro enojado
	{
		// Cejas internas
		if (id == 17 || id == 21) {
			*tx =  0.045f;
			*ty = -0.115f;
			*tz =  0.008f;
		}
		// Boca grande
		else if (id == 26) {
			*tx = -0.020f;
			*ty =  0.095f;
			*tz =  0.004f;
		}
		// Comisura y lateral
		else if (id == 27) {
			*tx = -0.135f;
			*ty =  0.075f;
			*tz =  0.004f;
		}
		else if (id == 28) {
			*tx = -0.115f;
			*ty =  0.045f;
			*tz =  0.004f;
		}
		// Parte inferior
		else if (id == 29) {
			*tx = -0.020f;
			*ty = -0.195f;
			*tz =  0.004f;
		}
		// Dientes superiores
		else if (id >= 23 && id <= 25) {
			*tx = -0.045f;
			*ty =  0.095f;
			*tz =  0.018f;
		}
		// Dientes inferiores
		else if (id >= 26 && id <= 28) {
			*tx = -0.065f;
			*ty = -0.085f;
			*tz =  0.018f;
		}
	}
	else if (estadoExpresion == 4) // rostro triste
	{
		// Centro superior
		if (id == 26) {
			*tx = -0.005f;
			*ty = -0.110f;
			*tz =  0.012f;
		}
		// Comisura externa
		else if (id == 27) {
			*tx = -0.130f;
			*ty = -0.155f;
			*tz =  0.012f;
		}
		// Tramo lateral
		else if (id == 28) {
			*tx = -0.095f;
			*ty = -0.125f;
			*tz =  0.012f;
		}
		// Parte inferior
		else if (id == 29) {
			*tx = -0.010f;
			*ty = -0.095f;
			*tz =  0.012f;
		}
		// Dientes
		else if (id >= 49 && id <= 54) {
			*tx = -0.020f;
			*ty = -0.110f;
			*tz = -0.180f;
		}
		// Cejas internas
		else if (id == 17 || id == 21) {
			*tx =  0.010f;
			*ty =  0.055f;
			*tz =  0.005f;
		}
	}
}


/* interpola los desplazamientos sobre la malla original sin modificarla */
PUNTO verticeFacial(int id,int reflejo,int origen,int destino,float mezcla)
{
	PUNTO p = mallaFacial[id].coordenada;
	float ax,ay,az,bx,by,bz;
	int anterior = estadoExpresion;
	mezcla = fmaxf(0.0f,fminf(1.0f,mezcla));
	estadoExpresion = origen;
	obtenerTraslacion(id,&ax,&ay,&az);
	estadoExpresion = destino;
	obtenerTraslacion(id,&bx,&by,&bz);
	estadoExpresion = anterior;
	p.x = (p.x+ax+(bx-ax)*mezcla)*reflejo;
	p.y += ay+(by-ay)*mezcla;
	p.z += az+(bz-az)*mezcla;
	return p;
}

/* invierte el orden de los vertices al reflejar para mantener normales exteriores */
void trianguloFacial(int indice,int reflejo,int origen,int destino,float mezcla,PUNTO puntos[3],int ids[3])
{
	for(int j = 0; j < 3; j++)
	{
		int k = (reflejo < 0 && j != 0) ? 3-j : j;
		ids[j] = conexiones[indice][k];
		puntos[j] = verticeFacial(ids[j],reflejo,origen,destino,mezcla);
	}
}

/* obtiene la normal exterior unitaria por producto cruz; no inventa normales */
int normalFacial(PUNTO a,PUNTO b,PUNTO c,PUNTO *normal)
{
	float x = (b.y-a.y)*(c.z-a.z)-(b.z-a.z)*(c.y-a.y);
	float y = (b.z-a.z)*(c.x-a.x)-(b.x-a.x)*(c.z-a.z);
	float z = (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
	float longitud = sqrtf(x*x+y*y+z*z);
	if(!isfinite(longitud) || longitud < 1e-8f) return 0;
	normal->x = x/longitud;
	normal->y = y/longitud;
	normal->z = z/longitud;
	return 1;
}

/* conserva las franjas de la textura original y oscurece las cuencas nuevas */
void texturaFacial(int triangulo,int id,float *u,float *v)
{
	*u = (mallaFacial[id].coordenada.x+1.0f)/2.0f;
	*v = 0.5f;
	if(triangulo >= 4 && triangulo <= 7) { *u = 0.5f; *v = 0.85f; }
	else if((triangulo >= 14 && triangulo <= 25) || triangulo >= INICIO_CUENCA)
	{ *u = 0.5f; *v = 0.25f; }
	else if(triangulo >= 72 && triangulo <= 80) { *u = 0.5f; *v = 0.05f; }
}
