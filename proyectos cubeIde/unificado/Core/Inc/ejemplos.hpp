#ifndef EJEMPLOS_HPP
#define EJEMPLOS_HPP

// El setup() y el loop() de cada ejemplo. Cual se ejecuta se elige en Core/Src/app/juego.cpp
namespace ejemploBotones  { void setup(); void loop(); }
namespace ejemploImu      { void setup(); void loop(); }
namespace ejemploPantalla { void setup(); void loop(); }

// Para elegirlos desde juego.cpp con una sola linea
struct Ejemplo
    {
    void (*setup)();
    void (*loop)();
    };

constexpr Ejemplo EJEMPLO_BOTONES  = {ejemploBotones::setup, ejemploBotones::loop};
constexpr Ejemplo EJEMPLO_IMU      = {ejemploImu::setup, ejemploImu::loop};
constexpr Ejemplo EJEMPLO_PANTALLA = {ejemploPantalla::setup, ejemploPantalla::loop};

#endif /* EJEMPLOS_HPP */
