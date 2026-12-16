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
// El Tamagotchi apunta sus propios botones al arrancar (Core/Src/nico/puente_botones.cpp):
//   A (azul) = CENTRO, B (PE7) = IZQUIERDO, C (PE8) = DERECHO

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

    // ---- Pantalla ----
    // No hay que iniciar nada: el Tamagotchi pide los frames el solo
    }

void loop()
    {
    if (ejemplo.loop != nullptr)
        {
        ejemplo.loop();
        return;
        }

    // ---- El Tamagotchi de Nico y Javier ----
    // Tiene su propio bucle de fotogramas dentro (menus, minijuegos, pokedex...), asi que esta llamada no vuelve.
    // Dibuja con la pantalla de Guillermo, lee sus botones, espera con esperar() y cuenta los pasos de "pasos" (arriba).
    App_Ejecutar();
    }
