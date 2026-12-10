
// MundoServidor.cpp: CMundo del servidor
// Hace la fisica del juego, avisa al logger y manda las coordenadas
// a los clientes por socket. Las teclas llegan en un hilo por cliente.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoServidor.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

// P2 (FIFO logger) y P5 (sockets + hilos)
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>

#define FIFO_LOGGER "/tmp/FIFO_logger"
// IP y puerto del servidor (para jugar en parejas: poner la IP de ifconfig)
#define IP_SERVIDOR "127.0.0.1"
#define PUERTO      12000
#define MAX_CLIENTES 2		// uno por raqueta
#define PUNTOS_FIN  3

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMundo::CMundo()
{
	Init();
}

CMundo::~CMundo()
{
	// P2: cerrar la tuberia hacia el logger
	close(fd_logger);
	// P5: cerrar los sockets
	for (int i = 0; i < (int)conexiones.size(); i++)
		conexiones[i].Close();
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
	sprintf(cad,"Jugador1: %d",puntos1);
	print(cad,10,0,1,1,1);
	sprintf(cad,"Jugador2: %d",puntos2);
	print(cad,650,0,1,1,1);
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
		esfera.velocidad.x=2+2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=2+2*rand()/(float)RAND_MAX;
		puntos2++;
		// P2: avisar al logger
		char cad[200];
		sprintf(cad, "Jugador 2 marca 1 punto, lleva un total de %d puntos.", puntos2);
		write(fd_logger, cad, strlen(cad) + 1);
	}

	if(fondo_dcho.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=-2-2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=-2-2*rand()/(float)RAND_MAX;
		puntos1++;
		// P2: avisar al logger
		char cad[200];
		sprintf(cad, "Jugador 1 marca 1 punto, lleva un total de %d puntos.", puntos1);
		write(fd_logger, cad, strlen(cad) + 1);
	}

	// P5: mandar las coordenadas a todos los clientes conectados
	char cad[200];
	sprintf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
		esfera.centro.x, esfera.centro.y,
		jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
		jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2,
		puntos1, puntos2);
	for (int i = 0; i < (int)conexiones.size(); i++)
		conexiones[i].Send(cad, sizeof(cad));

	// P2 (ejercicio propuesto): fin de la partida a los 3 puntos
	if (puntos1 >= PUNTOS_FIN || puntos2 >= PUNTOS_FIN)
	{
		// cierro yo todo y salgo con _exit: con exit() se destruye el mundo
		// mientras los hilos siguen usando los sockets -> violacion de segmento
		close(fd_logger);	// el logger termina
		for (int i = 0; i < (int)conexiones.size(); i++)
			conexiones[i].Close();	// los clientes terminan
		servidor.Close();
		_exit(0);
	}

}

void CMundo::OnKeyboardDown(unsigned char key, int x, int y)
{
	switch(key)
	{
	case 's':jugador1.velocidad.y=-4;break;
	case 'w':jugador1.velocidad.y=4;break;
	case 'l':jugador2.velocidad.y=-4;break;
	case 'o':jugador2.velocidad.y=4;break;
	}
}

// P5: hilo que acepta clientes
void* hilo_conexiones(void* d)
{
	CMundo* p = (CMundo*) d;
	p->GestionaConexiones();
	return NULL;
}

// al hilo de cada cliente hay que pasarle el mundo y el indice
struct DatosHilo {
	CMundo* mundo;
	int indice;
};

void* hilo_comandos(void* d)
{
	DatosHilo* datos = (DatosHilo*) d;
	datos->mundo->RecibeComandosJugador(datos->indice);
	delete datos;
	return NULL;
}

// P5: bucle infinito con accept(); por cada cliente: nombre, guardar y crear su hilo
void CMundo::GestionaConexiones()
{
	while (1) {
		Socket s = servidor.Accept();

		char nombre[100];
		if (s.Receive(nombre, sizeof(nombre)) <= 0) {
			usleep(100000);	// accept fallido o cliente que se va sin nombre
			continue;
		}

		if ((int)conexiones.size() >= MAX_CLIENTES) {
			printf("Partida llena, se rechaza a %s\n", nombre);
			s.Close();
			continue;
		}

		printf("Se ha conectado %s (raqueta %d)\n", nombre, (int)conexiones.size() + 1);
		conexiones.push_back(s);
		nombres.push_back(nombre);

		DatosHilo* datos = new DatosHilo;
		datos->mundo = this;
		datos->indice = conexiones.size() - 1;
		pthread_t thid;
		pthread_create(&thid, NULL, hilo_comandos, datos);
	}
}

// P5: recibe las teclas de un cliente. Indice 0 -> raqueta1, indice 1 -> raqueta2
void CMundo::RecibeComandosJugador(int indice)
{
	Raqueta& jugador = (indice == 0) ? jugador1 : jugador2;

	while (1) {
		usleep(10);
		char cad[100];
		if (conexiones[indice].Receive(cad, sizeof(cad)) <= 0) {
			printf("%s se ha desconectado\n", nombres[indice].c_str());
			break;
		}
		unsigned char key;
		sscanf(cad, "%c", &key);
		// cada cliente mueve SU raqueta, use w/s o o/l
		if (key == 's' || key == 'l') jugador.velocidad.y = -4;
		if (key == 'w' || key == 'o') jugador.velocidad.y = 4;
	}
}

void CMundo::Init()
{
	puntos1=0;
	puntos2=0;

	// P2: abrir la FIFO en escritura (la crea el logger, que se lanza antes)
	fd_logger = open(FIFO_LOGGER, O_WRONLY);
	if (fd_logger < 0) {
		perror("No se puede abrir la FIFO del logger");
		exit(1);
	}

	// si un cliente se va, send() daria SIGPIPE y mataria al servidor
	signal(SIGPIPE, SIG_IGN);

	// P5: enlazar el socket de conexion a la IP y puerto y ponerlo a escuchar
	if (servidor.InitServer((char*)IP_SERVIDOR, PUERTO) < 0) {
		printf("No se pudo iniciar el servidor\n");
		exit(1);
	}
	// reservo sitio para no mover el vector mientras lo usan los hilos
	conexiones.reserve(MAX_CLIENTES);
	nombres.reserve(MAX_CLIENTES);

	// P5: el accept() va en un hilo para no bloquear el juego
	pthread_create(&thid_conexiones, NULL, hilo_conexiones, this);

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
}
