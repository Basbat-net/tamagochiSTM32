#include "Pet.h"

Mascota::Mascota(float pesoInicial, int energiaInicial, int felicidadInicial,
    int suciedadInicial, int comidaInicial)
    : peso(pesoInicial), energia(energiaInicial),
    felicidad(felicidadInicial), suciedad(suciedadInicial),
    comida(comidaInicial), contadorSaltos(0),
    venenos(0), dosisPendientes(0),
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

    // [NUEVO] Enfermedad por venenos
    if (venenos >= VENENOS_MORTAL) {
        estado = EstadoMascota::MUERTO;
        causaMuerte = "Intoxicacion (demasiados venenos)";
        return;
    }
    if (dosisPendientes > 0) {
        estado = EstadoMascota::ENFERMO;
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

// [NUEVO] Recuperar energía (dormir, comida buena). Nunca pasa de 100.
void Mascota::descansar(int energiaGanada) {
    if (estado == EstadoMascota::MUERTO) return;
    energia += energiaGanada;
    if (energia > 100) energia = 100;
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

    // [NUEVO] Comida negativa = ha comido veneno (%)
    if (cantidad < 0) {
        registrarVeneno();
        if (estado == EstadoMascota::MUERTO) return;
    }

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

// [NUEVO] Minijuegos de botones (toques y secuencia)
void Mascota::registrarJuego(int felicidadGanada, int energiaGastada) {
    if (estado == EstadoMascota::MUERTO) return;

    felicidad += felicidadGanada;
    if (felicidad > 100) felicidad = 100;
    if (felicidad < 0) felicidad = 0;

    energia -= energiaGastada;
    if (energia < 0) energia = 0;

    actualizarEstado();
}

// [NUEVO] Laberinto con IMU:
//   - +1 punto de felicidad por paso
//   - -0.5 puntos de energia por paso
//   - Regeneracion de energia igual que JuegoCorrer (1 comida -> 1 energia hasta recuperar lo gastado)
int Mascota::registrarLaberinto(int pasos) {
    if (estado == EstadoMascota::MUERTO || pasos <= 0) return 0;

    felicidad += pasos;
    if (felicidad > 100) felicidad = 100;

    int energiaGastada = pasos / 2;
    energia -= energiaGastada;
    if (energia < 0) energia = 0;

    int energiaRecuperar = energiaGastada;
    int regenerada = 0;
    while (energiaRecuperar > 0 && energia < 100 && comida > 0) {
        comida -= 1;
        energia += 1;
        energiaRecuperar--;
        regenerada++;
    }

    actualizarEstado();
    return regenerada;
}

// [NUEVO] Enfermedad ------------------------------------------------------
void Mascota::registrarVeneno() {
    if (estado == EstadoMascota::MUERTO) return;

    venenos++;
    if (venenos >= VENENOS_ENFERMEDAD_GRAVE && dosisPendientes < 2) {
        dosisPendientes = 2;
    }
    else if (venenos >= VENENOS_ENFERMEDAD_LEVE && dosisPendientes < 1) {
        dosisPendientes = 1;
    }
    actualizarEstado();
}

void Mascota::aplicarMedicina() {
    if (estado == EstadoMascota::MUERTO || dosisPendientes <= 0) return;

    dosisPendientes--;
    if (dosisPendientes == 0) {
        venenos = 0;   // curada del todo: el contador vuelve a empezar
    }
    actualizarEstado();
}

bool Mascota::estaEnferma() const { return dosisPendientes > 0 && estado != EstadoMascota::MUERTO; }
int Mascota::obtenerDosisPendientes() const { return dosisPendientes; }
int Mascota::obtenerVenenos() const { return venenos; }

float Mascota::obtenerPeso() const { return peso; }
int Mascota::obtenerEnergia() const { return energia; }
int Mascota::obtenerFelicidad() const { return felicidad; }
int Mascota::obtenerSuciedad() const { return suciedad; }
int Mascota::obtenerComida() const { return comida; }
EstadoMascota Mascota::obtenerEstado() const { return estado; }
const char* Mascota::obtenerCausaMuerte() const { return causaMuerte; }

// [UNIFICADO] En mayusculas: la letra de Javier las ponia sola, la de Guillermo (grafico::texto) tiene minusculas
const char* Mascota::obtenerNombreEstado() const {
    switch (estado) {
    case EstadoMascota::DESPIERTO: return "DESPIERTO";
    case EstadoMascota::DURMIENDO: return "DURMIENDO";
    case EstadoMascota::FELIZ:     return "FELIZ";
    case EstadoMascota::TRISTE:    return "TRISTE";
    case EstadoMascota::ENFERMO:   return "ENFERMO";
    case EstadoMascota::MUERTO:    return "MUERTO";
    default:                       return "DESCONOCIDO";
    }
}