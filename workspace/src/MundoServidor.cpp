#include "MundoServidor.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <iostream>

#define FIFO_LOGGER "/tmp/tuberia"
#define IP_SERVIDOR "127.0.0.1"
#define PUERTO_SERVIDOR 5000

struct DatosHiloJugador {
    MundoServidor* mundo;
    int indice;
};

static void* hilo_conexiones(void* d)
{
    MundoServidor* p = (MundoServidor*)d;
    p->GestionaConexiones();
    return nullptr;
}

static void* hilo_comandos_jugador(void* d)
{
    DatosHiloJugador* args = (DatosHiloJugador*)d;
    args->mundo->RecibeComandosJugador(args->indice);
    delete args;
    return nullptr;
}

MundoServidor::MundoServidor()
{
    fifo_logger_fd = -1;
    Init();
}

MundoServidor::~MundoServidor()
{
    if (fifo_logger_fd >= 0) close(fifo_logger_fd);
}

void MundoServidor::InitGL()
{
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_COLOR_MATERIAL);

    glMatrixMode(GL_PROJECTION);
    gluPerspective(40.0, 800 / 600.0f, 0.1, 150);
}

static void print_texto(char *mensaje, int x, int y, float r, float g, float b)
{
    glDisable(GL_LIGHTING);

    glMatrixMode(GL_TEXTURE);
    glPushMatrix();
    glLoadIdentity();

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT));

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glColor3f(r, g, b);
    glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT) - 18 - y, 0);
    int len = strlen(mensaje);
    for (int i = 0; i < len; i++)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, mensaje[i]);

    glMatrixMode(GL_TEXTURE);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    glEnable(GL_DEPTH_TEST);
}

void MundoServidor::OnDraw()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    gluLookAt(0.0, 0, 17,
              0.0, 0.0, 0.0,
              0.0, 1.0, 0.0);

    char cad[100];
    sprintf(cad, "Jugador1: %d", puntos1);
    print_texto(cad, 10, 0, 1, 1, 1);
    sprintf(cad, "Jugador2: %d", puntos2);
    print_texto(cad, 650, 0, 1, 1, 1);

    for (size_t i = 0; i < paredes.size(); i++)
        paredes[i].Dibuja();

    fondo_izq.Dibuja();
    fondo_dcho.Dibuja();
    jugador1.Dibuja();
    jugador2.Dibuja();
    esfera.Dibuja();

    glutSwapBuffers();
}

void MundoServidor::GestionaConexiones()
{
    while (true) {
        Socket nuevo_cliente = servidor.Accept();

        char buf_nombre[128];
        memset(buf_nombre, 0, sizeof(buf_nombre));
        int bytes = nuevo_cliente.Receive(buf_nombre, sizeof(buf_nombre) - 1);
        std::string nombre_str = (bytes > 0) ? std::string(buf_nombre) : std::string("SinNombre");

        int indice_actual = (int)conexiones.size();
        conexiones.push_back(nuevo_cliente);
        nombres.push_back(nombre_str);

        std::cout << "Cliente conectado [" << indice_actual << "]: " << nombre_str << std::endl;

        DatosHiloJugador* args = new DatosHiloJugador{this, indice_actual};
        pthread_t th_jugador;
        if (pthread_create(&th_jugador, nullptr, hilo_comandos_jugador, args) != 0) {
            perror("Servidor: error al crear hilo de comandos del jugador");
            delete args;
        }
    }
}

void MundoServidor::RecibeComandosJugador(int indice)
{
    while (true) {
        char cad[64];
        memset(cad, 0, sizeof(cad));
        int n = conexiones[indice].Receive(cad, sizeof(cad) - 1);
        if (n > 0) {
            unsigned char key = (unsigned char)cad[0];
            if (indice == 0) {
                if (key == 's') jugador1.velocidad.y = -4;
                else if (key == 'w') jugador1.velocidad.y = 4;
                else if (key == ' ') jugador1.velocidad.y = 0;
            } else if (indice == 1) {
                if (key == 'l') jugador2.velocidad.y = -4;
                else if (key == 'o') jugador2.velocidad.y = 4;
                else if (key == ' ') jugador2.velocidad.y = 0;
            }
        } else {
            break;
        }
    }
}

void MundoServidor::OnTimer(int value)
{
    jugador1.Mueve(0.025f);
    jugador2.Mueve(0.025f);
    esfera.Mueve(0.025f);

    for (size_t i = 0; i < paredes.size(); i++) {
        paredes[i].Rebota(esfera);
        paredes[i].Rebota(jugador1);
        paredes[i].Rebota(jugador2);
    }

    if (jugador1.Rebota(esfera)) {
        if (esfera.velocidad.x < 0) esfera.velocidad.x = -esfera.velocidad.x;
        esfera.centro.x = jugador1.x1 + esfera.radio + 0.05f;
    }

    if (jugador2.Rebota(esfera)) {
        if (esfera.velocidad.x > 0) esfera.velocidad.x = -esfera.velocidad.x;
        esfera.centro.x = jugador2.x1 - esfera.radio - 0.05f;
    }

    if (fondo_izq.Rebota(esfera)) {
        esfera.centro.x = 0;
        esfera.centro.y = rand() / (float)RAND_MAX;
        esfera.velocidad.x = 2 + 2 * rand() / (float)RAND_MAX;
        esfera.velocidad.y = 2 + 2 * rand() / (float)RAND_MAX;
        puntos2++;

        if (fifo_logger_fd >= 0) {
            char mensaje[256];
            sprintf(mensaje, "Jugador 2 marca 1 punto, lleva un total de %d puntos.\n", puntos2);
            write(fifo_logger_fd, mensaje, strlen(mensaje));
        }
    }

    if (fondo_dcho.Rebota(esfera)) {
        esfera.centro.x = 0;
        esfera.centro.y = rand() / (float)RAND_MAX;
        esfera.velocidad.x = -2 - 2 * rand() / (float)RAND_MAX;
        esfera.velocidad.y = -2 - 2 * rand() / (float)RAND_MAX;
        puntos1++;

        if (fifo_logger_fd >= 0) {
            char mensaje[256];
            sprintf(mensaje, "Jugador 1 marca 1 punto, lleva un total de %d puntos.\n", puntos1);
            write(fifo_logger_fd, mensaje, strlen(mensaje));
        }
    }

    if (puntos1 >= 3 || puntos2 >= 3) {
        if (fifo_logger_fd >= 0) {
            char mensaje_fin[256];
            sprintf(mensaje_fin, "Fin de la partida\n");
            write(fifo_logger_fd, mensaje_fin, strlen(mensaje_fin));
            close(fifo_logger_fd);
        }
        exit(0);
    }

    char cad[256];
    sprintf(cad, "%f %f %f %f %f %f %f %f %f %f\n",
            esfera.centro.x, esfera.centro.y,
            jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
            jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2);

    int len = (int)strlen(cad);
    for (size_t i = 0; i < conexiones.size(); i++) {
        conexiones[i].Send(cad, len);
    }
}

void MundoServidor::Init()
{
    Plano p;
    p.x1 = -7; p.y1 = -5;
    p.x2 = 7;  p.y2 = -5;
    paredes.push_back(p);

    p.x1 = -7; p.y1 = 5;
    p.x2 = 7;  p.y2 = 5;
    paredes.push_back(p);

    fondo_izq.r = 0;
    fondo_izq.x1 = -7; fondo_izq.y1 = -5;
    fondo_izq.x2 = -7; fondo_izq.y2 = 5;

    fondo_dcho.r = 0;
    fondo_dcho.x1 = 7; fondo_dcho.y1 = -5;
    fondo_dcho.x2 = 7; fondo_dcho.y2 = 5;

    jugador1.g = 0;
    jugador1.x1 = -6; jugador1.y1 = -1;
    jugador1.x2 = -6; jugador1.y2 = 1;

    jugador2.g = 0;
    jugador2.x1 = 6; jugador2.y1 = -1;
    jugador2.x2 = 6; jugador2.y2 = 1;

    puntos1 = 0;
    puntos2 = 0;

    fifo_logger_fd = open(FIFO_LOGGER, O_WRONLY);
    if (fifo_logger_fd == -1) {
        perror("Servidor: error al abrir FIFO_LOGGER en modo escritura");
    }

    char ip_srv[64];
    snprintf(ip_srv, sizeof(ip_srv), "%s", IP_SERVIDOR);
    if (servidor.InitServer(ip_srv, PUERTO_SERVIDOR) < 0) {
        std::cerr << "Servidor: error al iniciar socket en " << ip_srv << ":" << PUERTO_SERVIDOR << std::endl;
    }

    if (pthread_create(&thid_conexiones, nullptr, hilo_conexiones, this) != 0) {
        perror("Servidor: error al crear hilo de conexiones");
    }
}
