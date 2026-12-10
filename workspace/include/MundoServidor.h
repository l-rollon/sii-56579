
#include <vector>
#include "Plano.h"


#pragma once


#include <pthread.h>
#include "Esfera.h"
#include "Raqueta.h"
#include "Socket.h"

class MundoServidor
{
public:
    MundoServidor();
    virtual ~MundoServidor();

    void Init();
    void InitGL();
    void OnTimer(int value);
    void OnDraw();
    void RecibeComandosJugador(int indice);
    void GestionaConexiones();

    Esfera esfera;
    std::vector<Plano> paredes;
    Plano fondo_izq;
    Plano fondo_dcho;
    Raqueta jugador1;
    Raqueta jugador2;

    int puntos1;
    int puntos2;

    int fifo_logger_fd;
    Socket servidor;
    std::vector<Socket> conexiones;
    std::vector<std::string> nombres;

    pthread_t thid_conexiones;
};







