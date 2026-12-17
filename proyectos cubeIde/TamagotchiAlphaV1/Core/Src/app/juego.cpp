// Punto de entrada de usuario en TamagotchiAlphaV1 (setup() una vez, loop() cada fotograma).
//
//   - Botones independientes (Core/Src/interfaces/botones/botones.cpp):
//       A = PC6 (IZQUIERDO)   pulsador a GND con pull-up interno
//       B = PC9 (CENTRO)      pulsador a GND con pull-up interno
//       C = PC8 (DERECHO)     pulsador a GND con pull-up interno
//   - Para probar un ejemplo de hardware de Guillermo, descomenta UNA linea al inicio de setup().

#include "main.h"
#include "ejemplos.hpp"
#include "usuario.hpp"
#include "botones.hpp"
#include "imu.hpp"
#include "pantalla.hpp"
#include "grafico.hpp"
#include "../tamagotchi/app.h"   // TamagotchiAlphaV1 (Core/Src/tamagotchi)

// ---- Datos de la IMU ----
// Los va escribiendo sola la IMU. Se leen con .leer(), por ejemplo: float x = inclinacionX.leer();
Compartido<bool> imuOk(false);              // false si el sensor no responde
Compartido<float> inclinacionX(0.0f);       // grados, positivo a la derecha
Compartido<float> inclinacionY(0.0f);       // grados, positivo hacia arriba
Compartido<uint32_t> pasos(0);              // pasos contados

// ---- Que hace cada boton ----
// TamagotchiAlphaV1 usa 3 pulsadores independientes a GND (pull-up interno):
//   A (PC6) = IZQUIERDO, B (PC9) = CENTRO, C (PC8) = DERECHO.
// Cada evento escribe en estas variables y el Tamagotchi las lee una vez por fotograma.
Compartido<bool> izqPulsado(false);         // apretado ahora mismo
Compartido<bool> centroPulsado(false);
Compartido<bool> derPulsado(false);
Compartido<uint8_t> izqPulsaciones(0);      // cuentan las pulsaciones (al Tamagotchi solo le importa que cambien)
Compartido<uint8_t> centroPulsaciones(0);
Compartido<uint8_t> derPulsaciones(0);
Compartido<uint8_t> centroCortas(0);        // pulsaciones cortas del CENTRO (OK / siguiente)
Compartido<uint8_t> centroLargas(0);        // pulsaciones largas del CENTRO, 800 ms (volver / salir)

static bool apretado()               { return true; }
static bool suelto()                 { return false; }
static uint8_t contarUna(uint8_t n)  { return static_cast<uint8_t>(n + 1); }

static void ligarBotonesTamagotchi()
    {
    // A (PC6) = IZQUIERDO
    escribirBoton(EventoBoton::Pulsacion, Boton::A, {crearEjecucionFunciones(apretado, izqPulsado),
                                                      crearEjecucionFunciones(contarUna, izqPulsaciones, izqPulsaciones)});
    escribirBoton(EventoBoton::Liberacion, Boton::A, {crearEjecucionFunciones(suelto, izqPulsado)});

    // B (PC9) = CENTRO (ademas, corta = OK y larga = volver)
    escribirBoton(EventoBoton::Pulsacion, Boton::B, {crearEjecucionFunciones(apretado, centroPulsado),
                                                      crearEjecucionFunciones(contarUna, centroPulsaciones, centroPulsaciones)});
    escribirBoton(EventoBoton::Liberacion, Boton::B, {crearEjecucionFunciones(suelto, centroPulsado)});
    escribirBoton(EventoBoton::PulsacionCorta, Boton::B, {crearEjecucionFunciones(contarUna, centroCortas, centroCortas)});
    escribirBoton(EventoBoton::PulsacionLarga, Boton::B, {crearEjecucionFunciones(contarUna, centroLargas, centroLargas)});

    // C (PC8) = DERECHO
    escribirBoton(EventoBoton::Pulsacion, Boton::C, {crearEjecucionFunciones(apretado, derPulsado),
                                                      crearEjecucionFunciones(contarUna, derPulsaciones, derPulsaciones)});
    escribirBoton(EventoBoton::Liberacion, Boton::C, {crearEjecucionFunciones(suelto, derPulsado)});
    }

static Ejemplo ejemplo = {nullptr, nullptr};     // vacio = se ejecuta TamagotchiAlphaV1

void setup()
    {
    // ---- Para probar un ejemplo, descomentar UNA de estas lineas ----
    // ejemplo = EJEMPLO_BOTONES;
    // ejemplo = EJEMPLO_IMU;
    // ejemplo = EJEMPLO_PANTALLA;

    if (ejemplo.setup != nullptr)
        {
        ejemplo.setup();
        return;
        }

    // ---- IMU ----
    imuArrancar(imuOk);                                 // empieza a medir
    imuOrientacionIniciar(inclinacionX, inclinacionY);  // dejar la placa quieta el primer segundo: ese es el 0
    imuPasosIniciar(pasos);

    // ---- Botones (PC6 = IZQ, PC9 = CENTRO, PC8 = DER) ----
    ligarBotonesTamagotchi();

    // ---- TamagotchiAlphaV1 ----
    App_Iniciar();
    }

void loop()
    {
    if (ejemplo.loop != nullptr)
        {
        ejemplo.loop();
        return;
        }

    App_Fotograma();
    }
