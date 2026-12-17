// Puente de la pantalla: el Lienzo de Nico dibuja directamente en los frames de Guillermo.
// (Antes el Lienzo tenia su propio buffer de 20 KB: ya no cabe en la RAM junto a los dos frames de 40 KB)
#include "puente.h"
#include <string.h>
#include "pantalla.hpp"

uint16_t* puenteFrameActual = nullptr;

static PrestamoFrame prestamo;                 // el frame que tenemos prestado para dibujar
static const Frame* ultimoMandado = nullptr;   // lo que hay ahora en la pantalla

uint16_t* puentePantallaPedirFrame()
    {
    if (!prestamo)
        {
        prestamo = pantallaObtener();          // espera a que la pantalla suelte uno
        }
    Frame* f = prestamo.frame();
    if (f == nullptr)
        {
        return nullptr;                        // no deberia pasar (sin limite de tiempo)
        }
    if (ultimoMandado != nullptr && ultimoMandado != f)
        {
        memcpy(f->pixeles, ultimoMandado->pixeles, sizeof(f->pixeles));   // seguimos donde lo dejamos
        }
    else if (ultimoMandado == nullptr)
        {
        memset(f->pixeles, 0, sizeof(f->pixeles));                         // el primero, en negro
        }
    puenteFrameActual = f->pixeles;
    return puenteFrameActual;
    }

void puentePantallaMostrar()
    {
    if (!prestamo)
        {
        puentePantallaPedirFrame();
        }
    ultimoMandado = prestamo.frame();
    puenteFrameActual = nullptr;
    prestamo.presentar();
    }
