// 1 = test activado, 0 = desactivado. Solo uno de los que dibujan en la pantalla puede estar a 1
#define ACTIVAR_TEST_PANTALLA_CICLO 0

// DEMO FINAL DE LA PANTALLA (paso 8): como se usa la pantalla desde una app, aplicando lo que aprendimos en las pruebas
//
// Es la mitad de la app del ciclo: pide un frame, dibuja la imagen ENTERA y lo presenta, una y otra vez. La otra mitad (compararlo con lo
// que ya hay en la pantalla y mandar solo lo que cambia) es la tarea de la pantalla de pantalla.cpp, que arranca sola con pantallaIniciar().
//
// No hay que tocar app.cpp: el fichero se registra solo (ver RegistroTest al final).
// Para desactivarlo, poner ACTIVAR_TEST_PANTALLA_CICLO a 0.
//
// Que se ve: un fondo blanco, una bola gris que va y viene (acelera, frena, para y vuelve) con un rastro detras, un titulo y los fps.
// Por la consola (SWV) sale una linea por segundo con los fps de la app, lo que ha mandado la pantalla y el tiempo de dibujo.

// (pend) LO QUE HE APRENDIDO CON LAS PRUEBAS EN LA PLACA (2026-12-15) y como se aplica aqui. Mas detalle en pantalla.hpp (REGLAS PARA ANIMAR)
//  - Con -O2 todo va MUCHISIMO mas rapido que con -O0 (dibujar: 13 ms -> 2,1 ms por frame). Ponerlo a nivel de proyecto, no de un fichero.
//  - Mover 1 pixel por frame casi elimina el tearing; con 2-3 pixeles se empieza a ver y con mas se ve claramente. Por eso mientras algo se
//    mueve se va a FPS_ANIMANDO fps, y el movimiento va en funcion del tiempo (animacion.hpp) para que el paso baje solo al subir los fps.
//  - Cuando no se mueve nada se baja a FPS_QUIETO: dibujar un frame igual al anterior no manda nada a la pantalla, pero cuesta CPU.
//  - El rastro queda mejor si su longitud es proporcional a la velocidad: cada copia es donde estaba la forma ESTELA_INTERVALO_MS antes.
//  - Menos contraste ayuda a que el tearing se note menos: gris sobre blanco, y un circulo se nota menos que un cuadrado.
//  - Un movimiento vertical casi no tiene tearing (MOVER_EN_HORIZONTAL 0).
//  - Limites medidos: forma pequeña ~264 fps, pantalla entera cambiando en cada frame ~36 fps (PRUEBA_ESTRES).

// Fps maximos de la app mientras algo se mueve, y cuando no se mueve nada. Se cuentan en milisegundos enteros (1000 / fps), asi que
// 120 sale 125 fps. Para ver el limite real de la pantalla, poner FPS_ANIMANDO a 1000
#define FPS_ANIMANDO 120
#define FPS_QUIETO 10

// El vaiven: lo que tarda en ir de un extremo al otro y lo que espera parada en cada extremo (animacion.hpp)
#define DURACION_TRAMO_MS 1500
#define PAUSA_EXTREMO_MS 300

// 1 = la bola va de izquierda a derecha (el caso que mas tearing tiene), 0 = baja por el lado derecho (el que casi no tiene)
#define MOVER_EN_HORIZONTAL 1

// El rastro: cuantas copias tenues se dibujan detras de la forma (0 = sin rastro) y cada cuantos milisegundos atras esta cada una
#define ESTELA_COPIAS 3
#define ESTELA_INTERVALO_MS 8

// Prueba de retroiluminacion y reposo (paso 7): 1 = cada 3 s cambia el brillo 100 -> 50 -> 10, duerme la pantalla, la despierta y vuelta
// a empezar. El brillo solo cambia de verdad si BLK esta cableado a PB7 (ver pantalla.cpp); el reposo funciona siempre
#define PRUEBA_RETROILUMINACION 0

// Prueba de estres: 1 = en cada frame cambian TODOS los pixeles (un color que cambia poco a poco), asi que cada frame se manda entero.
// Sirve para ver el limite real en el peor caso (unos 36 fps)
#define PRUEBA_ESTRES 0

#if ACTIVAR_TEST_PANTALLA_CICLO

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "rtos/prioridades.h"
#include "pantalla.hpp"
#include "grafico.hpp"
#include "animacion.hpp"

namespace
    {
    constexpr Pixel FONDO = Color::Blanco;
    constexpr Pixel FORMA = crearColor(80, 80, 80);       // gris oscuro: se ve bien y tiene menos contraste que el negro
    constexpr Pixel TEXTO = crearColor(40, 40, 40);

    constexpr int16_t DIAMETRO = 12;
    constexpr int16_t MARGEN = 2;
    constexpr int16_t FILA_BOLA = 72;                     // en horizontal, la fila de arriba de la bola
    constexpr int16_t COLUMNA_BOLA = 100;                 // en vertical, la columna de la izquierda de la bola

    // Una bola de DIAMETRO pixeles con la esquina de arriba a la izquierda en (x, y) y del color dado
    void dibujarBola(PrestamoFrame &frame, int16_t x, int16_t y, Pixel color)
        {
        // Un pixel esta dentro si su distancia al centro es como mucho el radio. Se compara el cuadrado de la distancia para no usar
        // raices, y se trabaja en medios pixeles para que el centro caiga entre pixeles y la bola salga simetrica con diametro par
        for (int fila = 0; fila < DIAMETRO; fila++)
            {
            for (int columna = 0; columna < DIAMETRO; columna++)
                {
                int dx = 2 * columna + 1 - DIAMETRO;
                int dy = 2 * fila + 1 - DIAMETRO;
                if (dx * dx + dy * dy <= DIAMETRO * DIAMETRO)
                    {
                    grafico::pixel(frame, static_cast<int16_t>(x + columna), static_cast<int16_t>(y + fila), color);
                    }
                }
            }
        }

    // Donde esta la bola en el instante "milisegundos": va y viene suavemente (animacion.hpp) por un solo eje
    void posicionBola(uint32_t milisegundos, int16_t &x, int16_t &y)
        {
        uint16_t progreso = animacionIdaYVuelta(milisegundos, DURACION_TRAMO_MS, PAUSA_EXTREMO_MS);
        if (MOVER_EN_HORIZONTAL)
            {
            x = static_cast<int16_t>(animacionInterpolar(MARGEN, PANTALLA_ANCHO - DIAMETRO - MARGEN, progreso));
            y = FILA_BOLA;
            }
        else
            {
            x = COLUMNA_BOLA;
            y = static_cast<int16_t>(animacionInterpolar(MARGEN, PANTALLA_ALTO - DIAMETRO - MARGEN, progreso));
            }
        }

    // true si la bola (o su rastro) se esta moviendo ahora: si no, se puede bajar el ritmo
    bool bolaMoviendose(uint32_t milisegundos)
        {
        int16_t x1, y1, x2, y2;
        posicionBola(milisegundos, x1, y1);
        posicionBola(milisegundos - (ESTELA_COPIAS * ESTELA_INTERVALO_MS + 20), x2, y2);   // el punto mas atras del rastro, y un poco mas
        return x1 != x2 || y1 != y2;
        }

    // Una imagen completa. La app dibuja SIEMPRE todo, desde cero: la pantalla compara con lo que ya tiene y solo manda lo que cambia
    void dibujarEscena(PrestamoFrame &frame, uint32_t milisegundos, uint32_t fpsMedidos)
        {
        grafico::rellenar(frame, FONDO);
        grafico::texto(frame, "Hola mundo!", 4, 6, TEXTO);

        // El rastro, de la copia mas lejana (la mas tenue) a la mas cercana, para que las cercanas queden encima. Cada copia es donde
        // estaba la bola hace un rato: si va rapido quedan separadas y el rastro es largo, si esta parada quedan todas debajo de ella
        for (int copia = ESTELA_COPIAS; copia >= 1; copia--)
            {
            int16_t x, y;
            posicionBola(milisegundos - static_cast<uint32_t>(copia) * ESTELA_INTERVALO_MS, x, y);
            uint8_t cantidad = static_cast<uint8_t>(255 * (ESTELA_COPIAS + 1 - copia) / (ESTELA_COPIAS + 1));
            dibujarBola(frame, x, y, mezclarColores(FONDO, FORMA, cantidad));
            }
        int16_t x, y;
        posicionBola(milisegundos, x, y);
        dibujarBola(frame, x, y, FORMA);

        char texto[24];
        snprintf(texto, sizeof(texto), "fps %lu", (unsigned long)fpsMedidos);
        grafico::texto(frame, texto, 4, 148, TEXTO);
        }

#if PRUEBA_ESTRES
    // Un color que sube y baja suavemente (onda triangular de 0 a 255) en cada canal, a distinta velocidad: cambia en todos los pixeles a
    // cada frame pero sin saltos bruscos, para que no sea un parpadeo molesto
    uint8_t onda(uint32_t n, uint32_t paso)
        {
        uint32_t v = (n * paso) % 512;
        return static_cast<uint8_t>(v > 255 ? 511 - v : v);
        }

    void dibujarEstres(PrestamoFrame &frame, uint32_t numero, uint32_t fpsMedidos)
        {
        grafico::rellenar(frame, crearColor(onda(numero, 3), onda(numero, 5), onda(numero, 7)));
        char texto[24];
        snprintf(texto, sizeof(texto), "fps %lu", (unsigned long)fpsMedidos);
        grafico::texto(frame, texto, 4, 4, Color::Blanco, 2);
        }
#endif

#if PRUEBA_RETROILUMINACION
    // Cada 3 s el siguiente paso: brillo 100, 50, 10, dormir, despertar (y vuelta a 100)
    void pasoRetroiluminacion(uint32_t milisegundos)
        {
        static uint32_t ultimoCambio = 0;
        static uint8_t paso = 0;
        if (milisegundos - ultimoCambio < 3000)
            {
            return;
            }
        ultimoCambio = milisegundos;
        switch (paso)
            {
            case 0: pantallaFijarRetroiluminacion(100); printf("DEMO: brillo 100\n"); break;
            case 1: pantallaFijarRetroiluminacion(50);  printf("DEMO: brillo 50\n");  break;
            case 2: pantallaFijarRetroiluminacion(10);  printf("DEMO: brillo 10\n");  break;
            case 3: pantallaDormir(true);               printf("DEMO: a dormir\n");  break;
            default: pantallaFijarRetroiluminacion(100); pantallaDormir(false); printf("DEMO: despierta\n"); break;
            }
        paso = (paso + 1) % 5;
        }
#endif

    // Contador de ciclos de la CPU (DWT): sirve para medir cuanto tarda el dibujo, en microsegundos (a 96 MHz, 96 ciclos = 1 us)
    void iniciarContadorCiclos()
        {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CYCCNT = 0;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
        }

    // La app: el ciclo es  pedir un frame -> dibujar -> presentarlo -> esperar al siguiente -> vuelta a empezar
    void tareaApp(void *)
        {
        iniciarContadorCiclos();
        TickType_t instanteAnterior = xTaskGetTickCount();

        // Medida de los fps: cada segundo se calcula lo que ha pasado en ese segundo
        TickType_t inicioVentana = instanteAnterior;
        uint32_t framesVentana = 0;
        uint32_t fpsMedidos = 0;
        uint32_t ciclosDibujo = 0;
        EstadoPantalla estadoVentana = pantallaEstado();
        uint32_t numero = 0;

        for (;;)
            {
            uint32_t ahora = HAL_GetTick();           // el movimiento depende del TIEMPO, no del numero de frame

            // Ritmo adaptativo: rapido mientras algo se mueve, lento cuando no. vTaskDelayUntil cuenta desde el instante anterior (no
            // desde ahora), asi lo que tarda en dibujar y mandar cuenta dentro del periodo y el ritmo no se va retrasando
            bool rapido = PRUEBA_ESTRES || bolaMoviendose(ahora);
            vTaskDelayUntil(&instanteAnterior, pdMS_TO_TICKS(1000 / (rapido ? FPS_ANIMANDO : FPS_QUIETO)));

#if PRUEBA_RETROILUMINACION
            pasoRetroiluminacion(ahora);
#endif

            // Si los dos frames estan ocupados (uno mandandose y otro esperando) se duerme AQUI hasta que la pantalla devuelva uno.
            // Por eso la app va siempre al ritmo de la pantalla sin hacer nada mas
            PrestamoFrame frame = pantallaObtener();
            if (!frame)
                {
                continue;
                }

            uint32_t inicioDibujo = DWT->CYCCNT;
#if PRUEBA_ESTRES
            dibujarEstres(frame, numero, fpsMedidos);
#else
            dibujarEscena(frame, HAL_GetTick(), fpsMedidos);
#endif
            ciclosDibujo += DWT->CYCCNT - inicioDibujo;
            frame.presentar();                        // el frame pasa a la pantalla y "frame" queda vacio
            numero++;
            framesVentana++;

            // Cada segundo: fps de la app, lo que ha hecho la pantalla en ese tiempo y lo que tarda el dibujo
            TickType_t ahoraTicks = xTaskGetTickCount();
            TickType_t transcurrido = ahoraTicks - inicioVentana;
            if (transcurrido >= pdMS_TO_TICKS(1000))
                {
                uint32_t milisegundos = transcurrido * 1000 / configTICK_RATE_HZ;
                fpsMedidos = (framesVentana * 1000 + milisegundos / 2) / milisegundos;    // redondeado
                EstadoPantalla estado = pantallaEstado();
                printf("APP: %lu fps | pantalla: %lu enviados, %lu sin cambios, %lu descartados, %lu errores | dibujo %lu us\n",
                       (unsigned long)fpsMedidos,
                       (unsigned long)(estado.framesEnviados - estadoVentana.framesEnviados),
                       (unsigned long)(estado.framesSinCambios - estadoVentana.framesSinCambios),
                       (unsigned long)(estado.framesDescartados - estadoVentana.framesDescartados),
                       (unsigned long)(estado.erroresEnvio - estadoVentana.erroresEnvio),
                       (unsigned long)((ciclosDibujo / framesVentana) / (SystemCoreClock / 1000000)));
                estadoVentana = estado;
                inicioVentana = ahoraTicks;
                framesVentana = 0;
                ciclosDibujo = 0;
                }
            }
        }

    // Objeto global: su constructor corre antes de main() y crea la tarea,
    // asi app.cpp no necesita ninguna linea para este test
    struct RegistroTest
        {
        RegistroTest()
            {
            if (xTaskCreate(tareaApp, "appPantalla", 768, nullptr, TASK_PRIO_APP, nullptr) != pdPASS)
                {
                Error_Handler();
                }
            }
        };

    RegistroTest registroTest;
    }

#endif /* ACTIVAR_TEST_PANTALLA_CICLO */
