#ifndef BUTTONS_HPP
#define BUTTONS_HPP

#include <stdint.h>
#include <initializer_list>
#include "common/compartido.hpp"
#include "common/estado.hpp"

// ---- Configuration ----
// Sampling is done once per millisecond, so 1 tick = 1 ms.
constexpr uint8_t  MUESTRAS_ANTIREBOTE   = 20;    // consecutive equal samples needed to accept a change (max 32)
constexpr uint16_t TICKS_PULSACION_LARGA = 800;   // ticks held after a confirmed Pulsacion to report a PulsacionLarga

static_assert(MUESTRAS_ANTIREBOTE >= 1 && MUESTRAS_ANTIREBOTE <= 32, "MUESTRAS_ANTIREBOTE must be 1..32");
static_assert(TICKS_PULSACION_LARGA >= 1, "TICKS_PULSACION_LARGA must be at least 1");

enum class EventoBoton : uint8_t
    {
    Ninguno,
    Pulsacion,
    Liberacion,
    PulsacionLarga,
    PulsacionCorta     // released without having reached PulsacionLarga. Sent just before Liberacion
    };

// Debouncer for ONE button. Pure logic, no hardware access.
// Call actualizar() once per tick with the raw sample (true = button at its active level).
struct AntirreboteBoton
    {
    uint32_t historial;        // last 32 samples, newest in bit 0
    uint16_t ticksMantenido;   // ticks since the Pulsacion was confirmed
    bool     pulsado;          // confirmed (debounced) state
    bool     largaDisparada;   // PulsacionLarga already reported for the current press

    // Starts assuming the button is released.
    // A button already held at boot is reported as a normal Pulsacion once it has been stable for MUESTRAS_ANTIREBOTE ticks.
    void iniciar();

    EventoBoton actualizar(bool muestra);

    // (pend) paso 4
    // true si el boton esta suelto y estable: no hay nada que muestrear hasta el proximo flanco
    bool estaEnReposo() const;
    };

// ---- Botones y listas de ejecuciones ----
constexpr uint8_t NUM_BOTONES = 3;
constexpr uint8_t MAX_EJECUCIONES_POR_LISTA = 8;

enum class Boton : uint8_t
    {
    A,
    B,
    C
    };

// Guarda la lista de ejecuciones de (evento, boton). Sustituye a la que hubiera.
// Una lista vacia borra lo que hubiera. Nunca bloquea.
// Errores: STATUS_INVALID_ARG (boton o evento invalido, ejecucion sin funcion),
//          STATUS_FULL (mas de MAX_EJECUCIONES_POR_LISTA ejecuciones), STATUS_NOT_READY (botonesIniciar no llamado).
status_t escribirBoton(EventoBoton evento, Boton boton, std::initializer_list<ejecucionFunciones> ejecuciones);

// Crea la cola y la tarea despachadora. Llamar una vez, antes de vTaskStartScheduler.
status_t botonesIniciar();

// Para la capa de puerto: llamar desde la interrupcion cuando el antirrebote da un evento.
// No bloquea. Si la cola esta llena el evento se pierde y se cuenta.
void botonesEventoDesdeISR(Boton boton, EventoBoton evento);

// (pend) paso 4: las dos funciones siguientes
// Para los handlers de interrupcion (se llaman desde callbacks_hal.cpp):
// Cada milisegundo mientras el temporizador de muestreo (TIM10) esta en marcha
void botonesMuestrearDesdeISR();
// Cuando salta la interrupcion externa (EXTI) de un pin de boton: arranca el muestreo
void botonesBordeDesdeISR();

// Cuantos eventos se han perdido por cola llena (para depurar)
uint32_t botonesEventosPerdidos();

#endif /* BUTTONS_HPP */
