#include "Pet.h"

Mascota::Mascota(float pesoInicial, int energiaInicial, int felicidadInicial,
    int suciedadInicial, int comidaInicial)
    : peso(pesoInicial), energia(energiaInicial),
    felicidad(felicidadInicial), suciedad(suciedadInicial),
    comida(comidaInicial), contadorSaltos(0),
    estado(EstadoMascota::DESPIERTO), causaMuerte("") {
    actualizarEstado();
}

void Mascota::actualizarEstado() {
    if (estado == EstadoMascota::MUERTO) return;

    if (comida >= 250) {
        estado = EstadoMascota::MUERTO;
        causaMuerte = "Empache (demasiada comida)";
        return;
    }

    if (suciedad >= 100) {
        estado = EstadoMascota::MUERTO;
        causaMuerte = "Infeccion por suciedad";
        return;
    }

    if (energia <= 0) {
        estado = EstadoMascota::MUERTO;
        causaMuerte = "Paro cardiaco (sin energia)";
        return;
    }

    if (peso <= 1.5f) {
        estado = EstadoMascota::MUERTO;
        causaMuerte = "Peso critico";
        return;
    }

    if (felicidad >= 75 && suciedad < 75) {
        estado = EstadoMascota::FELIZ;
    }
    else if (felicidad <= 30 || suciedad >= 75) {
        estado = EstadoMascota::TRISTE;
    }
    else {
        estado = EstadoMascota::DESPIERTO;
    }
}

void Mascota::registrarSalto() {
    if (estado == EstadoMascota::MUERTO) return;

    // 1. Cada salto gasta 3 de energía y suma 1 de suciedad
    energia -= 3;
    if (energia < 0) energia = 0;

    suciedad += 1;
    if (suciedad > 100) suciedad = 100;

    // 2. Recuperar hasta 3 de energía usando puntos de comida (1 comida -> 1 energía)
    int energiaRecuperar = 3;
    while (energiaRecuperar > 0 && energia < 100 && comida > 0) {
        comida -= 1;
        energia += 1;
        energiaRecuperar--;
    }

    // 3. Cada 25 saltos pierde 100 gramos (0.1 kg)
    contadorSaltos++;
    if (contadorSaltos >= 25) {
        contadorSaltos = 0;
        peso -= 0.1f;
        if (peso < 1.5f) peso = 1.5f;
    }

    actualizarEstado();
}

void Mascota::limpiar(int cantidad) {
    if (estado == EstadoMascota::MUERTO) return;

    suciedad -= cantidad;
    if (suciedad < 0) suciedad = 0;

    actualizarEstado();
}

void Mascota::cambiarComida(int cantidad, bool modoDesobediente) {
    if (estado == EstadoMascota::MUERTO) return;

    int comidaAnterior = comida;
    int limiteComida = modoDesobediente ? 250 : 100;

    comida += cantidad;
    if (comida > limiteComida) comida = limiteComida;
    if (comida < 0) comida = 0;

    // Si comió comida buena ($), sube 10 puntos de suciedad
    if (cantidad > 0) {
        suciedad += 1;
        if (suciedad > 100) suciedad = 100;

        // Si supera los 100 puntos de comida, cada 10 extra suma 0.25 kg
        if (modoDesobediente && comida > 100) {
            int bloquesAntes = (comidaAnterior > 100) ? (comidaAnterior - 100) / 10 : 0;
            int bloquesAhora = (comida - 100) / 10;
            if (bloquesAhora > bloquesAntes) {
                peso += (bloquesAhora - bloquesAntes) * 0.25f;
            }
        }
    }

    actualizarEstado();
}

float Mascota::obtenerPeso() const { return peso; }
int Mascota::obtenerEnergia() const { return energia; }
int Mascota::obtenerFelicidad() const { return felicidad; }
int Mascota::obtenerSuciedad() const { return suciedad; }
int Mascota::obtenerComida() const { return comida; }
EstadoMascota Mascota::obtenerEstado() const { return estado; }
const char* Mascota::obtenerCausaMuerte() const { return causaMuerte; }

const char* Mascota::obtenerNombreEstado() const {
    switch (estado) {
    case EstadoMascota::DESPIERTO: return "Despierto";
    case EstadoMascota::DURMIENDO: return "Durmiendo";
    case EstadoMascota::FELIZ:     return "Feliz";
    case EstadoMascota::TRISTE:    return "Triste";
    case EstadoMascota::MUERTO:    return "Muerto";
    default:                       return "Desconocido";
    }
}