#include "puente_hw.hpp"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "usuario.hpp"
#include "pantalla.hpp"
#include "botones.hpp"
#include "imu.hpp"
#include "haptica.hpp"

namespace {
    // --- Pantalla ---
    PrestamoFrame frameEnUso;

    // --- Botones (escritos por tareaDespachador, leidos por tareaUsuario) ---
    bool estadoMantenido[3] = { false, false, false };
    bool pendientePulso[3]  = { false, false, false };
    bool pendienteCorto     = false;
    bool pendienteLargo     = false;
    bool ignorarCentroHastaSoltar = false;

    // Foto de eventos para el fotograma actual
    bool mantenidoFrame[3] = { false, false, false };
    bool flancoFrame[3]    = { false, false, false };
    bool cortoFrame        = false;
    bool largoFrame        = false;

    template <int I>
    void cbPulsacion() {
        taskENTER_CRITICAL();
        estadoMantenido[I] = true;
        pendientePulso[I] = true;
        if (I == 1) ignorarCentroHastaSoltar = false;
        taskEXIT_CRITICAL();
    }

    template <int I>
    void cbLiberacion() {
        taskENTER_CRITICAL();
        estadoMantenido[I] = false;
        if (I == 1) ignorarCentroHastaSoltar = false;
        taskEXIT_CRITICAL();
    }

    void cbCentroCorto() {
        taskENTER_CRITICAL();
        if (!ignorarCentroHastaSoltar) {
            pendienteCorto = true;
        }
        taskEXIT_CRITICAL();
    }

    void cbCentroLargo() {
        taskENTER_CRITICAL();
        if (!ignorarCentroHastaSoltar) {
            pendienteLargo = true;
        }
        taskEXIT_CRITICAL();
    }

    // --- IMU (orientacion + cuentapasos) ---
    Compartido<bool> imuOk(false);
    Compartido<float> imuGradosX(0.0f);
    Compartido<float> imuGradosY(0.0f);
    Compartido<uint32_t> pasosImu(0);
    uint32_t pasosPrevios = 0;
}

void PuenteHw::iniciar() {
    // Botones: A = PC6 (Izquierdo), B = PC9 (Centro), C = PC8 (Derecho)
    escribirBoton(EventoBoton::Pulsacion,  Boton::A, { crearEjecucionFunciones(cbPulsacion<0>) });
    escribirBoton(EventoBoton::Liberacion, Boton::A, { crearEjecucionFunciones(cbLiberacion<0>) });

    escribirBoton(EventoBoton::Pulsacion,      Boton::B, { crearEjecucionFunciones(cbPulsacion<1>) });
    escribirBoton(EventoBoton::Liberacion,     Boton::B, { crearEjecucionFunciones(cbLiberacion<1>) });
    escribirBoton(EventoBoton::PulsacionCorta, Boton::B, { crearEjecucionFunciones(cbCentroCorto) });
    escribirBoton(EventoBoton::PulsacionLarga, Boton::B, { crearEjecucionFunciones(cbCentroLargo) });

    escribirBoton(EventoBoton::Pulsacion,  Boton::C, { crearEjecucionFunciones(cbPulsacion<2>) });
    escribirBoton(EventoBoton::Liberacion, Boton::C, { crearEjecucionFunciones(cbLiberacion<2>) });

    // IMU: arranca muestreo en segundo plano (si no esta conectada no bloquea)
    imuArrancar(imuOk);
    imuOrientacionIniciar(imuGradosX, imuGradosY);
    imuPasosIniciar(pasosImu);
    pasosPrevios = pasosImu.leer();
}

uint16_t* PuenteHw::obtenerFrame() {
    if (!frameEnUso) {
        frameEnUso = pantallaObtener();
    }
    return frameEnUso ? frameEnUso.frame()->pixeles : nullptr;
}

void PuenteHw::presentarFrame() {
    if (frameEnUso) {
        frameEnUso.presentar();
    }
}

void PuenteHw::botonesActualizar() {
    taskENTER_CRITICAL();
    for (int i = 0; i < 3; ++i) {
        mantenidoFrame[i] = estadoMantenido[i];
        flancoFrame[i]    = pendientePulso[i];
        pendientePulso[i] = false;
    }
    cortoFrame     = pendienteCorto;
    largoFrame     = pendienteLargo;
    pendienteCorto = false;
    pendienteLargo = false;
    taskEXIT_CRITICAL();
}

bool PuenteHw::botonMantenido(BotonTamagotchi b) {
    return mantenidoFrame[static_cast<int>(b)];
}

bool PuenteHw::botonPulsado(BotonTamagotchi b) {
    return flancoFrame[static_cast<int>(b)];
}

bool PuenteHw::botonCentroCorto() {
    return cortoFrame;
}

bool PuenteHw::botonCentroLargo() {
    return largoFrame;
}

void PuenteHw::botonesOlvidar() {
    taskENTER_CRITICAL();
    for (int i = 0; i < 3; ++i) {
        pendientePulso[i] = false;
        flancoFrame[i]    = false;
    }
    pendienteCorto = false;
    pendienteLargo = false;
    cortoFrame     = false;
    largoFrame     = false;
    if (estadoMantenido[1]) {
        ignorarCentroHastaSoltar = true;
    }
    taskEXIT_CRITICAL();
}

uint16_t PuenteHw::pasosNuevosImu() {
    uint32_t actual = pasosImu.leer();
    uint32_t delta = actual - pasosPrevios;
    pasosPrevios = actual;
    return (delta > 0xFFFFu) ? 0xFFFFu : static_cast<uint16_t>(delta);
}

bool PuenteHw::imuDisponible() {
    return imuOk.leer();
}

float PuenteHw::inclinacionX() {
    return imuGradosX.leer();
}

float PuenteHw::inclinacionY() {
    return imuGradosY.leer();
}

void PuenteHw::vibrarMs(uint32_t duracionMs) {
    vibrar(duracionMs);
}

uint32_t PuenteHw::ahoraMs() {
    return HAL_GetTick();
}

uint32_t PuenteHw::semillaAleatoria() {
    return HAL_GetTick() ^ (DWT->CYCCNT << 4) ^ (SysTick->VAL << 8);
}

void PuenteHw::esperarMs(uint32_t ms) {
    if (ms > 0) {
        esperar(ms);
    }
}

void PuenteHw::esperarHastaFotograma(uint32_t inicioMs, uint32_t periodoMs) {
    uint32_t transcurrido = HAL_GetTick() - inicioMs;
    if (transcurrido < periodoMs) {
        esperar(periodoMs - transcurrido);
    }
    else {
        esperar(1);
    }
}
