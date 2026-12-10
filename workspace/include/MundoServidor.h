// MundoServidor.h: CMundo del programa servidor
//
//////////////////////////////////////////////////////////////////////

#if !defined(MUNDOSERVIDOR_H)
#define MUNDOSERVIDOR_H

#include <vector>
#include <string>
#include <pthread.h>
#include "Plano.h"

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "Esfera.h"
#include "Raqueta.h"
#include "Socket.h"


class CMundo  
{
public:
	void Init();
	CMundo();
	virtual ~CMundo();	
	
	void InitGL();	
	void OnKeyboardDown(unsigned char key, int x, int y);
	void OnTimer(int value);
	void OnDraw();	

	Esfera esfera;
	std::vector<Plano> paredes;
	Plano fondo_izq;
	Plano fondo_dcho;
	Raqueta jugador1;
	Raqueta jugador2;

	int puntos1;
	int puntos2;

	// P2: tuberia (FIFO) hacia el logger
	int fd_logger;

	// P5: socket de conexion + un socket por cada cliente conectado
	Socket servidor;
	std::vector<Socket> conexiones;
	std::vector<std::string> nombres;
	pthread_t thid_conexiones;
	void GestionaConexiones();
	void RecibeComandosJugador(int indice);
};

#endif // !defined(MUNDOSERVIDOR_H)
