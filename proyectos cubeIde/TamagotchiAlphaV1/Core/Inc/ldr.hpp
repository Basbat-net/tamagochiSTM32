#ifndef LDR_HPP
#define LDR_HPP

#include <stdint.h>
#include "common/estado.hpp"

// =====================================================================
//  Sensor de luz LDR por ADC1 en el pin PA1 (ADC1_IN1)
//
//  Montaje recomendado (divisor de tension con LDR suelto + R = 10 kOhm):
//      3V (3.3V) --- [ LDR ] ---+--- PA1 (ADC1_IN1)
//                               |
//                           [ 10 kOhm ]
//                               |
//                              GND
//    - Con luz (DIA):    resistencia del LDR baja -> tension ALTA en PA1 -> ADC alto
//    - Oscuridad (NOCHE): resistencia del LDR sube -> tension BAJA en PA1 -> ADC bajo
//
//  Si usas un modulo LDR de 3 o 4 pines (AO) cuya salida BAJA con luz
//  (algunos modulos KY-018 / LM393 vienen invertidos), cambia LDR_LUZ_ES_ALTO a false.
// =====================================================================

constexpr bool     LDR_LUZ_ES_ALTO         = true;   // true: mas luz = mayor voltaje en PA1
constexpr uint16_t LDR_UMBRAL_NOCHE        = 1400;   // por debajo de este valor (0..4095) entra en NOCHE
constexpr uint16_t LDR_UMBRAL_DIA          = 2000;   // por encima de este valor (0..4095) vuelve a DIA
constexpr uint32_t LDR_PERIODO_MUESTREO_MS = 150;    // una lectura cada 150 ms (~20 us por conversion)

// Configura PA1 como entrada analogica y arranca ADC1 (12 bits).
// Llamar una sola vez desde main() antes de vTaskStartScheduler().
status_t ldrIniciar();

// Toma una nueva muestra si ha pasado LDR_PERIODO_MUESTREO_MS, actualiza
// el filtro de media movil y aplica histeresis para decidir DIA / NOCHE.
void ldrActualizar();

// true si el sensor detecta oscuridad (NOCHE), false si detecta luz (DIA).
bool ldrEsNoche();

// Valor ADC filtrado (0..4095) leido directamente en PA1 (util para calibrar).
uint16_t ldrValorCrudo();

// Nivel de luz normalizado (0 = oscuridad total, 4095 = luz maxima), ya teniendo
// en cuenta LDR_LUZ_ES_ALTO.
uint16_t ldrNivelLuz();

#endif /* LDR_HPP */
