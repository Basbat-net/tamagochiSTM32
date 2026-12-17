#pragma once
#include <cstdint>

// =====================================================================
//  Puente entre el Tamagotchi (interfaz retro + minijuegos de tft_nico)
//  y los drivers FreeRTOS/DMA de Guillermo (pantalla, botones, IMU, haptica).
//
//  Mantiene separados los espacios de nombres (Color, Boton, PoseMascota)
//  para no tocar ninguno de los drivers base de unificado.
// =====================================================================

enum class BotonTamagotchi : uint8_t {
    IZQUIERDO = 0,   // Boton::A -> PC6 (pulsador a GND, pull-up interno)
    CENTRO    = 1,   // Boton::B -> PC9 (pulsador a GND, pull-up interno)
    DERECHO   = 2    // Boton::C -> PC8 (pulsador a GND, pull-up interno)
};

namespace PuenteHw {
    // Registra callbacks de los 3 botones y arranca el cuentapasos de la IMU.
    void iniciar();

    // Pantalla TFT ST7735 (SPI2 + DMA + doble buffer + refresco parcial)
    uint16_t* obtenerFrame();
    void presentarFrame();

    // Botones (EXTI + TIM10 + antirrebote + vibracion automatica)
    void botonesActualizar();
    bool botonMantenido(BotonTamagotchi b);
    bool botonPulsado(BotonTamagotchi b);
    bool botonCentroCorto();
    bool botonCentroLargo();
    void botonesOlvidar();

    // IMU MPU6050 (cuentapasos real para abrir huevos + orientacion lista para juegos)
    uint16_t pasosNuevosImu();
    bool imuDisponible();
    float inclinacionX();
    float inclinacionY();

    // Motor de vibracion (PE9 + MOSFET)
    void vibrarMs(uint32_t duracionMs);

    // Tiempo cooperativo con FreeRTOS
    uint32_t ahoraMs();
    uint32_t semillaAleatoria();
    void esperarMs(uint32_t ms);
    void esperarHastaFotograma(uint32_t inicioMs, uint32_t periodoMs);
}
