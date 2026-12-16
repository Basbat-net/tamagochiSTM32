// [UNIFICADO] Antes leia PC6/PA0/PC8 a mano. Ahora usa los botones de Guillermo
// (antirrebote, pulsacion corta y larga) a traves de puente_botones.cpp.
// La forma de usarlo desde app.cpp no cambia.
#include "Botones.h"
#include "puente.h"

namespace {
    EstadoPuenteBotones anterior = {};
    bool estable[3] = {};
    bool flanco[3] = {};
    bool eventoCorto = false, eventoLargo = false;
    bool ignorarCentro = false;   // el CENTRO seguia pulsado al llamar a olvidar(): esa pulsacion ya no cuenta
}

void Botones::iniciar() {
    puenteBotonesIniciar();
    anterior = puenteBotonesLeer();
}

void Botones::actualizar() {
    EstadoPuenteBotones ahora = puenteBotonesLeer();
    for (int i = 0; i < 3; ++i) {
        estable[i] = ahora.mantenido[i];
        flanco[i] = (ahora.pulsaciones[i] != anterior.pulsaciones[i]);
    }
    eventoCorto = (ahora.cortas != anterior.cortas);
    eventoLargo = (ahora.largas != anterior.largas);
    if (ignorarCentro) {
        eventoCorto = eventoLargo = false;
        if (!ahora.mantenido[1]) ignorarCentro = false;   // ya se ha soltado
    }
    anterior = ahora;
}

bool Botones::mantenido(BotonFisico b) { return estable[static_cast<int>(b)]; }
bool Botones::pulsado(BotonFisico b)   { return flanco[static_cast<int>(b)]; }
bool Botones::centroCorto()            { return eventoCorto; }
bool Botones::centroLargo()            { return eventoLargo; }

void Botones::olvidar() {
    anterior = puenteBotonesLeer();
    for (int i = 0; i < 3; ++i) flanco[i] = false;
    eventoCorto = eventoLargo = false;
    ignorarCentro = anterior.mantenido[1];   // como antes: el CENTRO que sigue pulsado ya no cuenta
}
