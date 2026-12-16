// 1 = ejemplo activado, 0 = desactivado. Solo uno de los ejemplos o tests que dibujan en la pantalla puede estar a 1
#define ACTIVAR_EJEMPLO_BOTONES 0

// EJEMPLO DE LOS BOTONES: pulsacion corta y larga de tres botones, cambiando lo que hacen en marcha
//
// Montaje:
//   A -> PA0, el boton azul de la placa (no hay que cablear nada)
//   B -> PE7, un boton entre PE7 y 3V (con resistencia de pull-down a GND)
//   C -> PE8, un boton entre PE8 y 3V (con resistencia de pull-down a GND)
//
// Cada 30 segundos cambia de juego (los botones pasan a hacer otra cosa):
//
//                  CONTADOR                        CUADRADO
//   boton     corta        larga            corta              larga
//     A       +1           a 0              otro color         relleno / borde
//     B       -1           -10              a la izquierda     mas pequeno
//     C       +10          x2               a la derecha       mas grande
//
// Como funciona: con escribirBoton se dice que funciones se ejecutan en cada (evento, boton). No hay que mirar los botones en loop().
//   - PulsacionCorta: se ha apretado y soltado rapido.  PulsacionLarga: se ha mantenido 800 ms. Nunca saltan las dos a la vez.
//   - El primer juego se pone en setup() y luego se cambia desde loop(): se puede hacer en cualquier sitio y en cualquier momento.
//   - Las funciones reciben y devuelven variables Compartido<>: crearEjecucionFunciones(funcion, donde guardar, parametros...)

#if ACTIVAR_EJEMPLO_BOTONES

#include "main.h"
#include <stdio.h>
#include "usuario.hpp"
#include "botones.hpp"
#include "pantalla.hpp"
#include "grafico.hpp"

namespace
    {
    constexpr uint32_t DURACION_JUEGO_MS = 30000;
    constexpr uint32_t ESPERA_ENTRE_FRAMES_MS = 33;

    constexpr Pixel FONDO = Color::Blanco;
    constexpr Pixel TEXTO = crearColor(40, 40, 40);

    // ---- Juego 1: contador ----
    Compartido<int> contador(0);

    int masUno(int v)     { return v + 1; }
    int menosUno(int v)   { return v - 1; }
    int masDiez(int v)    { return v + 10; }
    int aCero()           { return 0; }
    int menosDiez(int v)  { return v - 10; }
    int doble(int v)      { return v * 2; }

    // ---- Juego 2: cuadrado ----
    constexpr int NUM_COLORES = 4;
    Compartido<int> color(0);
    Compartido<int> posicionX(50);
    Compartido<int> lado(28);
    Compartido<bool> relleno(true);

    int otroColor(int c)        { return (c + 1) % NUM_COLORES; }
    int izquierda(int x)        { return x >= 10 ? x - 10 : x; }
    int derecha(int x)          { return x <= 80 ? x + 10 : x; }
    bool alternar(bool actual)  { return !actual; }
    int encoger(int l)          { return l > 8 ? l - 8 : l; }
    int crecer(int l)           { return l < 44 ? l + 8 : l; }

    // ---- Ligar los botones ----
    // Cada llamada se lee asi:  escribirBoton(cuando, que boton, {que hacer});
    // y lo de dentro:           crearEjecucionFunciones(funcion, donde se guarda lo que devuelve, sus parametros...)
    // Por ejemplo (masUno, contador, contador) significa:  contador = masUno(contador)
    // Volver a llamar con el mismo (cuando, boton) sustituye lo que hubiera: asi se cambia de juego

    void ligarContador()
        {
        // Boton A: corta suma 1, larga pone a 0
        escribirBoton(EventoBoton::PulsacionCorta, Boton::A, {crearEjecucionFunciones(masUno, contador, contador)});
        escribirBoton(EventoBoton::PulsacionLarga, Boton::A, {crearEjecucionFunciones(aCero, contador)});

        // Boton B: corta resta 1, larga resta 10
        escribirBoton(EventoBoton::PulsacionCorta, Boton::B, {crearEjecucionFunciones(menosUno, contador, contador)});
        escribirBoton(EventoBoton::PulsacionLarga, Boton::B, {crearEjecucionFunciones(menosDiez, contador, contador)});

        // Boton C: corta suma 10, larga multiplica por 2
        escribirBoton(EventoBoton::PulsacionCorta, Boton::C, {crearEjecucionFunciones(masDiez, contador, contador)});
        escribirBoton(EventoBoton::PulsacionLarga, Boton::C, {crearEjecucionFunciones(doble, contador, contador)});
        }

    void ligarCuadrado()
        {
        // Boton A: corta cambia de color, larga alterna relleno y borde
        escribirBoton(EventoBoton::PulsacionCorta, Boton::A, {crearEjecucionFunciones(otroColor, color, color)});
        escribirBoton(EventoBoton::PulsacionLarga, Boton::A, {crearEjecucionFunciones(alternar, relleno, relleno)});

        // Boton B: corta mueve a la izquierda, larga encoge
        escribirBoton(EventoBoton::PulsacionCorta, Boton::B, {crearEjecucionFunciones(izquierda, posicionX, posicionX)});
        escribirBoton(EventoBoton::PulsacionLarga, Boton::B, {crearEjecucionFunciones(encoger, lado, lado)});

        // Boton C: corta mueve a la derecha, larga agranda
        escribirBoton(EventoBoton::PulsacionCorta, Boton::C, {crearEjecucionFunciones(derecha, posicionX, posicionX)});
        escribirBoton(EventoBoton::PulsacionLarga, Boton::C, {crearEjecucionFunciones(crecer, lado, lado)});
        }

    // ---- Para pintar que botones estan apretados (no cambia entre juegos) ----
    Compartido<bool> pulsado[NUM_BOTONES];       // true mientras esta apretado

    bool si() { return true; }
    bool no() { return false; }

    void ligarIndicadores()
        {
        for (int i = 0; i < NUM_BOTONES; i++)
            {
            const Boton boton = static_cast<Boton>(i);
            escribirBoton(EventoBoton::Pulsacion, boton, {crearEjecucionFunciones(si, pulsado[i])});    // pulsado[i] = true
            escribirBoton(EventoBoton::Liberacion, boton, {crearEjecucionFunciones(no, pulsado[i])});   // pulsado[i] = false
            }
        }

    // ---- Pantalla (auxiliar) ----
    // debajo de esto da un poco igual es la parte gráfica
    bool juegoCuadrado = false;
    uint32_t inicioJuegoMs = 0;

    void dibujar(PrestamoFrame &frame, uint32_t segundosRestantes)
        {
        char linea[24];
        grafico::rellenar(frame, FONDO);
        snprintf(linea, sizeof(linea), "%s  %lus", juegoCuadrado ? "CUADRADO" : "CONTADOR", (unsigned long)segundosRestantes);
        grafico::texto(frame, linea, 4, 4, TEXTO);

        // Que hace cada boton: corta / larga
        grafico::texto(frame, juegoCuadrado ? "A color / relleno" : "A +1  / a 0", 4, 18, TEXTO);
        grafico::texto(frame, juegoCuadrado ? "B izq / menor" : "B -1  / -10", 4, 28, TEXTO);
        grafico::texto(frame, juegoCuadrado ? "C der / mayor" : "C +10 / x2", 4, 38, TEXTO);

        if (juegoCuadrado)
            {
            static const Pixel COLORES[NUM_COLORES] = {Color::Rojo, Color::Verde, Color::Azul, Color::Negro};
            const int16_t x = static_cast<int16_t>(posicionX.leer());
            const int16_t l = static_cast<int16_t>(lado.leer());
            const int16_t y = static_cast<int16_t>(92 - l / 2);
            if (relleno.leer())
                {
                grafico::rectanguloRelleno(frame, x, y, l, l, COLORES[color.leer()]);
                }
            else
                {
                grafico::rectangulo(frame, x, y, l, l, COLORES[color.leer()], 3);
                }
            }
        else
            {
            snprintf(linea, sizeof(linea), "%d", contador.leer());
            grafico::texto(frame, linea, 20, 80, TEXTO, 3);
            }

        // Un circulo por boton: relleno mientras esta apretado
        static const char *const NOMBRES[NUM_BOTONES] = {"A", "B", "C"};
        for (int i = 0; i < NUM_BOTONES; i++)
            {
            const int16_t x = static_cast<int16_t>(24 + i * 40);
            if (pulsado[i].leer())
                {
                grafico::circuloRelleno(frame, x, 132, 10, Color::Azul);
                }
            else
                {
                grafico::circulo(frame, x, 132, 10, TEXTO);
                }
            grafico::texto(frame, NOMBRES[i], static_cast<int16_t>(x - 2), 147, TEXTO);
            }
        }
    }

void setup()
    {
    ligarIndicadores();
    ligarContador();                 // el primer juego
    inicioJuegoMs = HAL_GetTick();
    }

void loop()
    {
    // Cada 30 segundos se cambia lo que hacen los botones, desde aqui
    if (HAL_GetTick() - inicioJuegoMs >= DURACION_JUEGO_MS)
        {
        inicioJuegoMs = HAL_GetTick();
        juegoCuadrado = !juegoCuadrado;
        if (juegoCuadrado)
            {
            ligarCuadrado();
            }
        else
            {
            ligarContador();
            }
        }

    const uint32_t restanMs = DURACION_JUEGO_MS - (HAL_GetTick() - inicioJuegoMs);
    PrestamoFrame frame = pantallaObtener();
    dibujar(frame, (restanMs + 999) / 1000);
    frame.presentar();
    esperar(ESPERA_ENTRE_FRAMES_MS);
    }

#endif /* ACTIVAR_EJEMPLO_BOTONES */
