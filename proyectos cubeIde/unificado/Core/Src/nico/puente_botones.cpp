// Puente de los botones: los eventos de Guillermo (escribirBoton) se apuntan aqui
// y el juego de Nico los lee una vez por fotograma con Botones::actualizar().
#include "puente.h"
#include "usuario.hpp"
#include "botones.hpp"
#include "common/compartido.hpp"

// Las funciones de abajo las ejecuta la tarea de los botones de Guillermo y el juego las lee desde
// la suya: son bytes sueltos (se escriben de una vez) y se leen con una copia protegida
static volatile bool    mantenido[3];
static volatile uint8_t pulsaciones[3];
static volatile uint8_t cortas = 0;
static volatile uint8_t largas = 0;

// Nico: 0 = IZQUIERDO, 1 = CENTRO, 2 = DERECHO
static void izqPulsa()   { mantenido[0] = true; pulsaciones[0] = pulsaciones[0] + 1; }
static void izqSuelta()  { mantenido[0] = false; }
static void cenPulsa()   { mantenido[1] = true; pulsaciones[1] = pulsaciones[1] + 1; }
static void cenSuelta()  { mantenido[1] = false; }
static void cenCorta()   { cortas = cortas + 1; }
static void cenLarga()   { largas = largas + 1; }
static void derPulsa()   { mantenido[2] = true; pulsaciones[2] = pulsaciones[2] + 1; }
static void derSuelta()  { mantenido[2] = false; }

void puenteBotonesIniciar()
    {
    // IZQUIERDO = B (PE7), CENTRO = A (boton azul), DERECHO = C (PE8)
    escribirBoton(EventoBoton::Pulsacion,      Boton::B, {crearEjecucionFunciones(izqPulsa)});
    escribirBoton(EventoBoton::Liberacion,     Boton::B, {crearEjecucionFunciones(izqSuelta)});
    escribirBoton(EventoBoton::Pulsacion,      Boton::A, {crearEjecucionFunciones(cenPulsa)});
    escribirBoton(EventoBoton::Liberacion,     Boton::A, {crearEjecucionFunciones(cenSuelta)});
    escribirBoton(EventoBoton::PulsacionCorta, Boton::A, {crearEjecucionFunciones(cenCorta)});
    escribirBoton(EventoBoton::PulsacionLarga, Boton::A, {crearEjecucionFunciones(cenLarga)});
    escribirBoton(EventoBoton::Pulsacion,      Boton::C, {crearEjecucionFunciones(derPulsa)});
    escribirBoton(EventoBoton::Liberacion,     Boton::C, {crearEjecucionFunciones(derSuelta)});
    }

EstadoPuenteBotones puenteBotonesLeer()
    {
    EstadoPuenteBotones e;
    taskENTER_CRITICAL();
    for (int i = 0; i < 3; ++i)
        {
        e.mantenido[i] = mantenido[i];
        e.pulsaciones[i] = pulsaciones[i];
        }
    e.cortas = cortas;
    e.largas = largas;
    taskEXIT_CRITICAL();
    return e;
    }

void puenteEsperar(uint32_t ms)
    {
    esperar(ms);
    }

// Los pasos los cuenta la IMU de Guillermo en la variable "pasos" de juego.cpp
extern Compartido<uint32_t> pasos;

uint32_t puentePasosTotales()
    {
    return pasos.leer();
    }
