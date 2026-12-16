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

// ---- Datos de la IMU ----
// Los va escribiendo sola la IMU. Se leen con .leer(), por ejemplo: float x = inclinacionX.leer();
Compartido<bool> imuOk(false);              // false si el sensor no responde
Compartido<float> inclinacionX(0.0f);       // grados, positivo a la derecha
Compartido<float> inclinacionY(0.0f);       // grados, positivo hacia arriba
Compartido<uint32_t> pasos(0);              // pasos contados

// ---- Que hace cada boton ----
// Rellenad la que os haga falta. Deben ser cortas: nada de esperar() ni bucles largos aqui dentro.
// Si cambian una variable que tambien usa loop(), que sea Compartido<>.
void aCorta() { }
void aLarga() { }
void bCorta() { }
void bLarga() { }
void cCorta() { }
void cLarga() { }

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

    // ---- Botones ----  (A = boton azul, B = PE7, C = PE8)
    escribirBoton(EventoBoton::PulsacionCorta, Boton::A, {crearEjecucionFunciones(aCorta)});
    escribirBoton(EventoBoton::PulsacionLarga, Boton::A, {crearEjecucionFunciones(aLarga)});
    escribirBoton(EventoBoton::PulsacionCorta, Boton::B, {crearEjecucionFunciones(bCorta)});
    escribirBoton(EventoBoton::PulsacionLarga, Boton::B, {crearEjecucionFunciones(bLarga)});
    escribirBoton(EventoBoton::PulsacionCorta, Boton::C, {crearEjecucionFunciones(cCorta)});
    escribirBoton(EventoBoton::PulsacionLarga, Boton::C, {crearEjecucionFunciones(cLarga)});

    // ---- IMU ----
    imuArrancar(imuOk);                                 // empieza a medir
    imuOrientacionIniciar(inclinacionX, inclinacionY);  // dejar la placa quieta el primer segundo: ese es el 0
    imuPasosIniciar(pasos);

    // ---- Pantalla ----
    // No hay que iniciar nada: en loop() se pide un frame, se dibuja y se presenta
    }

void loop()
    {
    if (ejemplo.loop != nullptr)
        {
        ejemplo.loop();
        return;
        }

    // Una y otra vez: actualizar el juego y dibujar

    PrestamoFrame frame = pantallaObtener();
    grafico::rellenar(frame, Color::Blanco);

    // ... dibujar aqui ...

    frame.presentar();
    esperar(33);      // unas 30 veces por segundo
    }
