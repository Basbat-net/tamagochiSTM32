// 1 = ejemplo activado, 0 = desactivado. Solo uno de los ejemplos o tests que dibujan en la pantalla puede estar a 1
#define ACTIVAR_EJEMPLO_IMU 0

// (pend) EJEMPLO DE LA IMU: modo orientacion y modo pasos
//
// NO PROBADO EN LA PLACA todavia con esta API.
//
// Que se ve: los grados inclinados en x, en y y en total, los pasos, una flecha roja hacia donde se inclina y si el IMU responde.
// Al arrancar, dejar la placa quieta un segundo: es el 0 de la orientacion.
//
// Como se usa la IMU (todo esta en imu.hpp):
//   imuIniciar()                        una vez, en main
//   imuArrancar(imuOk)                  empieza a muestrear; imuOk dice si el sensor responde
//   imuOrientacionIniciar(x, y) / Parar
//   imuPasosIniciar(pasos) / Parar, imuPasosReiniciar()
//   imuParar()                          apaga todo (aqui no se usa)
//
// La pantalla solo se usa para ver el resultado: tendra su propio ejemplo.
//
// Requisitos del montaje:
//   - Pantalla (ST7735, SPI2). Nombre del pin en el modulo -> pin de la placa (los mismos de pantalla.cpp):
//         SCL -> PB13      (reloj del SPI)
//         SDA -> PB15      (datos del SPI, MOSI)
//         CS  -> PB12
//         DC  -> PB14
//         RES -> PB1
//         BLK -> 3V        (luz de fondo. A PB7 si se quiere controlar el brillo)
//         VCC -> 3V        (no anotado en el codigo: comprobar en el modulo)
//         GND -> GND
//   - IMU: SCL=PA8, SDA=PB4, con resistencias de 4,7k a 3V en SDA y SCL (ver la memoria del proyecto).
//   - Los ejes: derecha = +Y del sensor, arriba = +X. Si van al reves, cambiar SIGNO_X o SIGNO_Y en imu.cpp.
//
// No usa nada de RTOS: solo define setup() y loop() (ver usuario.hpp, y el final de este fichero).

#if ACTIVAR_EJEMPLO_IMU

#include "main.h"
#include <stdio.h>
#include <math.h>
#include "common/compartido.hpp"
#include "imu.hpp"
#include "pantalla.hpp"
#include "grafico.hpp"
#include "usuario.hpp"

namespace
    {
    // ---------------------------------------------------------------------------------------------------
    // (pend) Las variables que actualiza la IMU
    // ---------------------------------------------------------------------------------------------------
    // Las escribe la IMU por debajo y las lee este ejemplo. Son globales: tienen que existir mientras los modos esten encendidos
    Compartido<bool> imuOk(false);
    Compartido<float> gradosX(0.0f);
    Compartido<float> gradosY(0.0f);
    Compartido<uint32_t> pasos(0);

    // Ignorar esta parte, la pantalla está explicada en otro ejemplo
    constexpr uint32_t ESPERA_ENTRE_FRAMES_MS = 33;      // unos 30 fps

    constexpr int16_t CAMPO_X = 4;
    constexpr int16_t CAMPO_Y = 52;
    constexpr int16_t CAMPO_ANCHO = 120;
    constexpr int16_t CAMPO_ALTO = 106;

    constexpr float FLECHA_LARGO_MAXIMO = 48.0f;         // pixeles con 90 grados
    constexpr float FLECHA_MINIMO_GRADOS = 3.0f;

    constexpr Pixel FONDO = Color::Blanco;
    constexpr Pixel TEXTO = crearColor(40, 40, 40);
    constexpr Pixel BORDE = crearColor(150, 150, 150);

    // Flecha desde el centro del recuadro. La direccion la dan los dos ejes a la vez y el largo los grados totales (90 grados = el maximo)
    void dibujarFlecha(PrestamoFrame &frame, float gradosX, float gradosY, float total)
        {
        const float cx = CAMPO_X + CAMPO_ANCHO / 2.0f;
        const float cy = CAMPO_Y + CAMPO_ALTO / 2.0f;
        const float ux = gradosX / total;
        const float uy = gradosY / total;               // en la pantalla la Y crece hacia abajo
        const float largo = FLECHA_LARGO_MAXIMO * fminf(total / 90.0f, 1.0f);
        const float px = cx + ux * largo;
        const float py = cy + uy * largo;
        const int16_t puntaX = static_cast<int16_t>(lroundf(px));
        const int16_t puntaY = static_cast<int16_t>(lroundf(py));
        grafico::linea(frame, static_cast<int16_t>(lroundf(cx)), static_cast<int16_t>(lroundf(cy)), puntaX, puntaY, Color::Rojo);
        // Las dos aletas de la punta: hacia atras y a cada lado
        grafico::linea(frame, puntaX, puntaY, static_cast<int16_t>(lroundf(px - 7 * ux - 4 * uy)),
                       static_cast<int16_t>(lroundf(py - 7 * uy + 4 * ux)), Color::Rojo);
        grafico::linea(frame, puntaX, puntaY, static_cast<int16_t>(lroundf(px - 7 * ux + 4 * uy)),
                       static_cast<int16_t>(lroundf(py - 7 * uy - 4 * ux)), Color::Rojo);
        }

    // Ejemplo de una implementación que podeis hacer con las variables
    void dibujarEscena(PrestamoFrame &frame)
        {
        char texto[24];
        const float x = gradosX.leer(); // IMPORTANTE, las variables se actualizan con gradosX.leer(), si no el valor está desfasado
        const float y = gradosY.leer();
        const float total = sqrtf(x * x + y * y);

        grafico::rellenar(frame, FONDO);
        snprintf(texto, sizeof(texto), "x %+4ld grados", lroundf(x));
        grafico::texto(frame, texto, 4, 4, TEXTO);
        snprintf(texto, sizeof(texto), "y %+4ld grados", lroundf(y));
        grafico::texto(frame, texto, 4, 15, TEXTO);
        snprintf(texto, sizeof(texto), "total %3ld", lroundf(total));
        grafico::texto(frame, texto, 4, 27, TEXTO);
        snprintf(texto, sizeof(texto), "pasos %lu", (unsigned long)pasos.leer()); // aqui igual, llamais .leer() para cada ver que hagais cosas
        grafico::texto(frame, texto, 66, 27, TEXTO);
        grafico::texto(frame, imuOk.leer() ? "IMU ok" : "IMU no responde", 4, 39, TEXTO);

        grafico::rectangulo(frame, CAMPO_X, CAMPO_Y, CAMPO_ANCHO, CAMPO_ALTO, BORDE);
        if (total >= FLECHA_MINIMO_GRADOS)
            {
            dibujarFlecha(frame, x, y, total);
            }
        }
    }

// He implementado el setup() y loop de arduino para que podais usar las cosas más comodamente y no tengais que andar metiendoos con rtos
void setup()
    {
    imuArrancar(imuOk); // esta es la funcion que va al principio del código, pone a punto todas las cosas del imu
    imuOrientacionIniciar(gradosX, gradosY);	// el modo de orientacion
    imuPasosIniciar(pasos);			// el modo de pasos
    }

void loop()
    {
	// todo esto de la pantalla no lo mireis aqui miradlo en el ejemplo de la pantalla
    PrestamoFrame frame = pantallaObtener();
    dibujarEscena(frame); // esta es la funcion donde está el ejemplo
    frame.presentar();
    esperar(ESPERA_ENTRE_FRAMES_MS);
    }

#endif /* ACTIVAR_EJEMPLO_IMU */
