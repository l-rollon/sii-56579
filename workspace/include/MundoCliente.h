#pragma once

#include <vector>
#include "Plano.h"
#include "Esfera.h"
#include "Raqueta.h"
#include "DatosMemCompartida.h"
#include "Socket.h"

class MundoCliente
{
public:
    void Init();
    MundoCliente();
    virtual ~MundoCliente();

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

    Socket sock_servidor;

    DatosMemCompartida *datos;
    int shm_fd;
};




