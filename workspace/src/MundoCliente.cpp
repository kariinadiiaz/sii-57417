
// MundoCliente.cpp: CMundo del cliente
// No calcula el juego: recibe las coordenadas del servidor por socket,
// las dibuja, le manda las teclas y comparte datos con el bot.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoCliente.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

// P3 (fichero proyectado, bot) y P5 (socket con el servidor)
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define FICHERO_BOT "/tmp/datos_bot"
// IP y puerto del servidor (en parejas: la IP del ordenador del servidor)
#define IP_SERVIDOR "127.0.0.1"
#define PUERTO      12000

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMundo::CMundo()
{
	Init();
}

CMundo::~CMundo()
{
	// P5: cerrar el socket
	s_comunicacion.Close();
	// P3: deshacer la proyeccion en memoria
	munmap(pdatos, sizeof(DatosMemCompartida));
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
	// P5: recibir las coordenadas del servidor
	// (TCP puede partir el mensaje, asi que leo hasta tener los 200 bytes)
	char cad[200];
	int leidos = 0;
	while (leidos < (int)sizeof(cad)) {
		int n = s_comunicacion.Receive(cad + leidos, sizeof(cad) - leidos);
		if (n <= 0)
			exit(0);	// el servidor ha cerrado (fin de partida)
		leidos += n;
	}
	// actualizar los atributos con los datos recibidos
	sscanf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
		&esfera.centro.x, &esfera.centro.y,
		&jugador1.x1, &jugador1.y1, &jugador1.x2, &jugador1.y2,
		&jugador2.x1, &jugador2.y1, &jugador2.x2, &jugador2.y2,
		&puntos1, &puntos2);

	// P3: pasar al bot la posicion de la esfera y la raqueta1
	pdatos->esfera = esfera;
	pdatos->raqueta1 = jugador1;
	// P3: aplicar la accion del bot (se envia al servidor como una tecla)
	if (pdatos->accion == 1) OnKeyboardDown('w', 0, 0);
	else if (pdatos->accion == -1) OnKeyboardDown('s', 0, 0);
}

void CMundo::OnKeyboardDown(unsigned char key, int x, int y)
{
	// P5: enviar la tecla al servidor por el socket
	char cad[100];
	sprintf(cad, "%c", key);
	s_comunicacion.Send(cad, strlen(cad) + 1);
}

void CMundo::Init()
{
	puntos1=0;
	puntos2=0;


	// P5: pedir el nombre por teclado
	char nombre[100];
	printf("Introduce tu nombre: ");
	fflush(stdout);
	if (scanf("%99s", nombre) != 1)
		strcpy(nombre, "Anonimo");

	// P5: conectarse al servidor y mandarle el nombre
	if (s_comunicacion.Connect((char*)IP_SERVIDOR, PUERTO) < 0) {
		printf("No se pudo conectar (¿esta lanzado el servidor?)\n");
		exit(1);
	}
	s_comunicacion.Send(nombre, strlen(nombre) + 1);

	// P3: crear el fichero del tamaño de DatosMemCompartida (open + ftruncate)
	int fd = open(FICHERO_BOT, O_RDWR | O_CREAT | O_TRUNC, 0666);
	if (fd < 0) {
		perror("No se puede crear el fichero del bot");
		exit(1);
	}
	ftruncate(fd, sizeof(DatosMemCompartida));
	// P3: proyectarlo en memoria
	char* direccion = (char*)mmap(NULL, sizeof(DatosMemCompartida),
	                              PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (direccion == MAP_FAILED) {
		perror("Error en mmap");
		exit(1);
	}
	// P3: cerrar el descriptor y guardar la direccion
	close(fd);
	pdatos = (DatosMemCompartida*)direccion;
	pdatos->accion = 0;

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
