// Punto de entrada de usuario en TamagotchiAlphaV1 (llamado por usuario.cpp bajo FreeRTOS).
//
//   - Por defecto arranca el Tamagotchi completo (menus retro, Pokedex, huevos con IMU,
//     guardado en Flash y todos los minijuegos).
//   - Si quieres probar alguno de los ejemplos de hardware de Guillermo, descomenta UNA
//     de las lineas de ejemplo dentro de setup().

#include "main.h"
#include "ejemplos.hpp"
#include "usuario.hpp"
#include "tamagotchi_app.hpp"

static Ejemplo ejemplo = {nullptr, nullptr};     // vacio = se ejecuta TamagotchiAlphaV1

void setup()
    {
    // ---- Para probar un ejemplo de hardware de Guillermo, descomentar UNA de estas lineas ----
    // ejemplo = EJEMPLO_BOTONES;
    // ejemplo = EJEMPLO_IMU;
    // ejemplo = EJEMPLO_PANTALLA;

    if (ejemplo.setup != nullptr)
        {
        ejemplo.setup();
        return;
        }

    Tamagotchi_Iniciar();
    }

void loop()
    {
    if (ejemplo.loop != nullptr)
        {
        ejemplo.loop();
        return;
        }

    Tamagotchi_Paso();
    }
