// Mundo.cpp: implementation of the CMundo class.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "glut.h"
#include "MundoServidor.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
struct DatosHilo {
    CMundo* mundo;
    int indice;
};

void* hilo_conexiones(void* d)
{
    CMundo* p = (CMundo*) d;
    p->GestionaConexiones();
    return NULL;
}

void* hilo_comandos(void* d)
{
    DatosHilo* datos = (DatosHilo*) d;
    CMundo* p = datos->mundo;
    int indice = datos->indice;
    delete datos;
    p->RecibeComandosJugador(indice);
    return NULL;
}
CMundo::CMundo()
{
	Init();
}

CMundo::~CMundo()
{
       for (size_t i = 0; i < conexiones.size(); i++) {
    conexiones[i].Close();
}
servidor.Close();
}

void CMundo::InitGL()
{
	//Habilitamos las luces, la renderizacion y el color de los materiales
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_COLOR_MATERIAL);
	
	glMatrixMode(GL_PROJECTION);
	gluPerspective( 40.0, 800/600.0f, 0.1, 150);
}

void print(char *mensaje, int x, int y, float r, float g, float b)
{
	glDisable (GL_LIGHTING);

	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT) );

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glColor3f(r,g,b);
	glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT)-18-y, 0);
	int len = strlen (mensaje );
	for (int i = 0; i < len; i++) 
		glutBitmapCharacter (GLUT_BITMAP_HELVETICA_18, mensaje[i] );
		
	glMatrixMode(GL_TEXTURE);
	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glEnable( GL_DEPTH_TEST );
}
void CMundo::OnDraw()
{
	//Borrado de la pantalla	
   	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//Para definir el punto de vista
	glMatrixMode(GL_MODELVIEW);	
	glLoadIdentity();
	
	gluLookAt(0.0, 0, 17,  // posicion del ojo
		0.0, 0.0, 0.0,      // hacia que punto mira  (0,0,0) 
		0.0, 1.0, 0.0);      // definimos hacia arriba (eje Y)    

	/////////////////
	///////////
	//		AQUI EMPIEZA MI DIBUJO
	char cad[100];
const char* nom1 = (nombres.size() > 0) ? nombres[0].c_str() : "Jugador1";
const char* nom2 = (nombres.size() > 1) ? nombres[1].c_str() : "Jugador2";

sprintf(cad, "%s: %d", nom1, puntos1);
print(cad, 10, 0, 1, 1, 1);
sprintf(cad, "%s: %d", nom2, puntos2);
print(cad, 650, 0, 1, 1, 1);
	int i;
	for(i=0;i<paredes.size();i++)
		paredes[i].Dibuja();

	fondo_izq.Dibuja();
	fondo_dcho.Dibuja();
	jugador1.Dibuja();
	jugador2.Dibuja();
	esfera.Dibuja();

	/////////////////
	///////////
	//		AQUI TERMINA MI DIBUJO
	////////////////////////////

	//Al final, cambiar el buffer
	glutSwapBuffers();
}

void CMundo::OnTimer(int value)
{	

	jugador1.Mueve(0.025f);
	jugador2.Mueve(0.025f);
	esfera.Mueve(0.025f);
	int i;
	for(i=0;i<paredes.size();i++)
	{
		paredes[i].Rebota(esfera);
		paredes[i].Rebota(jugador1);
		paredes[i].Rebota(jugador2);
	}

	jugador1.Rebota(esfera);
	jugador2.Rebota(esfera);
	if(fondo_izq.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=1+1*rand()/(float)RAND_MAX;
		esfera.velocidad.y=1+1*rand()/(float)RAND_MAX;
		puntos2++;
	}
	
	char mensaje[256];
	int longitud=sprintf(mensaje, "Jugador 2 marca 1 punto,lleva un total de %d puntos. \n",puntos2);
	if(fd_fifo !=-1) write(fd_fifo,mensaje,longitud);
	

	if(fondo_dcho.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=-1-1*rand()/(float)RAND_MAX;
		esfera.velocidad.y=-1-1*rand()/(float)RAND_MAX;
		puntos1++;
	}
	//terminar juego
	if(puntos1>=10 || puntos2>=10){
	 exit(0);
	}
	char cad[200];
sprintf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
        esfera.centro.x, esfera.centro.y,
        jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
        jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2,
        puntos1, puntos2);
for (size_t i = 0; i < conexiones.size(); i++) {
    conexiones[i].Send(cad, sizeof(cad));
}

}

void CMundo::OnKeyboardDown(unsigned char key, int x, int y)
{


	
}

void CMundo::Init()
{

//abrir tuberia
        fd_fifo=open("/tmp/fifo_tenis",O_WRONLY);
        conexiones.reserve(10); // Evita que el vector mueva memoria mientras los hilos leen
        nombres.reserve(10);
char ip[] = "127.0.0.1";
servidor.InitServer(ip, 5000);
pthread_create(&thid1, NULL, hilo_conexiones, this);

	Plano p;
//pared inferior
	p.x1=-7;p.y1=-5;
	p.x2=7;p.y2=-5;
	paredes.push_back(p);

//superior
	p.x1=-7;p.y1=5;
	p.x2=7;p.y2=5;
	paredes.push_back(p);

	fondo_izq.r=0;
	fondo_izq.x1=-7;fondo_izq.y1=-5;
	fondo_izq.x2=-7;fondo_izq.y2=5;

	fondo_dcho.r=0;
	fondo_dcho.x1=7;fondo_dcho.y1=-5;
	fondo_dcho.x2=7;fondo_dcho.y2=5;

	//a la izq
	jugador1.g=0;
	jugador1.x1=-6;jugador1.y1=-1;
	jugador1.x2=-6;jugador1.y2=1;

	//a la dcha
	jugador2.g=0;
	jugador2.x1=6;jugador2.y1=-1;
	jugador2.x2=6;jugador2.y2=1;
	
	//velocidad esfera
	esfera.velocidad.x=1.5f;
	esfera.velocidad.y=1.5f;
}
void CMundo::GestionaConexiones()
{
    while (1) {
        Socket cliente = servidor.Accept();
        char nombre[50];
        if (cliente.Receive(nombre, sizeof(nombre)) > 0) {
            printf("Cliente conectado: %s\n", nombre);
            conexiones.push_back(cliente);
            nombres.push_back(std::string(nombre));

            int indice = conexiones.size() - 1;
            DatosHilo* datos = new DatosHilo{this, indice};
            pthread_t th;
            pthread_create(&th, NULL, hilo_comandos, datos);
        }
    }
}

void CMundo::RecibeComandosJugador(int indice)
{
    while (1) {
        usleep(10);
        char cad[100];
        if (conexiones[indice].Receive(cad, sizeof(cad)) <= 0) {
            break; // El cliente se desconectó
        }
        unsigned char key;
        sscanf(cad, "%c", &key);

        if (indice == 0) {
            if (key == 's') jugador1.velocidad.y = -6;
            if (key == 'w') jugador1.velocidad.y = 6;
            if (key == 'x') jugador1.velocidad.y = 0;
        } else if (indice == 1) {
            if (key == 'l' || key == 's') jugador2.velocidad.y = -6;
            if (key == 'o' || key == 'w') jugador2.velocidad.y = 6;
        }
    }
}
