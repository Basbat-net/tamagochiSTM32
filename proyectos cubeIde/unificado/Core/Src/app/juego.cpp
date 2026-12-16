// AQUI VA VUESTRO CODIGO. setup() se ejecuta una vez y loop() se repite para siempre.
//
//   - Solo puede haber un setup() y un loop() en todo el proyecto: no los repitais en otros ficheros.
//     Lo mejor es que cada uno haga sus funciones (en su fichero) y que desde aqui solo se llamen.
//   - Para esperar usad esperar(ms), no HAL_Delay.
//   - Para probar un ejemplo (Core/Src/ejemplos), descomentar su linea al principio de setup().

#include "main.h"
#include "ejemplos.hpp"
#include "usuario.hpp"
#include "botones.hpp"
#include "imu.hpp"
#include "pantalla.hpp"
#include "grafico.hpp"
#include "../nico/app.h"   // el Tamagotchi de Nico y Javier (Core/Src/nico)

// ---- Datos de la IMU ----
// Los va escribiendo sola la IMU. Se leen con .leer(), por ejemplo: float x = inclinacionX.leer();
Compartido<bool> imuOk(false);              // false si el sensor no responde
Compartido<float> inclinacionX(0.0f);       // grados, positivo a la derecha
Compartido<float> inclinacionY(0.0f);       // grados, positivo hacia arriba
Compartido<uint32_t> pasos(0);              // pasos contados

// ---- Que hace cada boton ----
// El Tamagotchi tiene 3 botones: A (azul, PA0) = CENTRO, B (PE7) = IZQUIERDO, C (PE8) = DERECHO.
// Cada evento escribe en estas variables y el Tamagotchi las lee una vez por fotograma (Core/Src/nico/Botones.cpp).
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

// escribirBoton(cuando, que boton, {que hacer}). Por ejemplo (contarUna, izqPulsaciones, izqPulsaciones) es:
// izqPulsaciones = contarUna(izqPulsaciones)
static void ligarBotonesTamagotchi()
    {
    // B = IZQUIERDO
    escribirBoton(EventoBoton::Pulsacion, Boton::B, {crearEjecucionFunciones(apretado, izqPulsado),
                                                      crearEjecucionFunciones(contarUna, izqPulsaciones, izqPulsaciones)});
    escribirBoton(EventoBoton::Liberacion, Boton::B, {crearEjecucionFunciones(suelto, izqPulsado)});

    // A = CENTRO (ademas, corta = OK y larga = volver)
    escribirBoton(EventoBoton::Pulsacion, Boton::A, {crearEjecucionFunciones(apretado, centroPulsado),
                                                      crearEjecucionFunciones(contarUna, centroPulsaciones, centroPulsaciones)});
    escribirBoton(EventoBoton::Liberacion, Boton::A, {crearEjecucionFunciones(suelto, centroPulsado)});
    escribirBoton(EventoBoton::PulsacionCorta, Boton::A, {crearEjecucionFunciones(contarUna, centroCortas, centroCortas)});
    escribirBoton(EventoBoton::PulsacionLarga, Boton::A, {crearEjecucionFunciones(contarUna, centroLargas, centroLargas)});

    // C = DERECHO
    escribirBoton(EventoBoton::Pulsacion, Boton::C, {crearEjecucionFunciones(apretado, derPulsado),
                                                      crearEjecucionFunciones(contarUna, derPulsaciones, derPulsaciones)});
    escribirBoton(EventoBoton::Liberacion, Boton::C, {crearEjecucionFunciones(suelto, derPulsado)});
    }

static Ejemplo ejemplo = {nullptr, nullptr};     // vacio = se ejecuta vuestro codigo

void setup()
    {
    // ---- Para probar un ejemplo, descomentar UNA de estas lineas ----
    // ejemplo = EJEMPLO_BOTONES;
    // ejemplo = EJEMPLO_IMU;
    // ejemplo = EJEMPLO_PANTALLA;

    if (ejemplo.setup != nullptr)       // con un ejemplo activo no se hace nada mas de vuestro codigo
        {
        ejemplo.setup();
        return;
        }

    // ---- IMU ----
    imuArrancar(imuOk);                                 // empieza a medir
    imuOrientacionIniciar(inclinacionX, inclinacionY);  // dejar la placa quieta el primer segundo: ese es el 0
    imuPasosIniciar(pasos);

    // ---- Botones ----
    ligarBotonesTamagotchi();

    // ---- El Tamagotchi de Nico y Javier ----
    App_Iniciar();

    // ---- Pantalla ----
    // No hay que iniciar nada: el Tamagotchi pide los frames con pantallaObtener() (Core/Src/nico/dibujo.cpp)
    }

void loop()
    {
    if (ejemplo.loop != nullptr)
        {
        ejemplo.loop();
        return;
        }

    // ---- El Tamagotchi de Nico y Javier ----
    // Un fotograma cada vuelta: lee los botones de arriba, mueve las cosas segun el tiempo que ha pasado,
    // dibuja con pantallaObtener() + grafico:: + presentar() y vuelve. Cuenta los pasos de "pasos" (arriba).
    App_Fotograma();
    }
