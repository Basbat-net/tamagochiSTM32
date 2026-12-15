// (pend) EJEMPLO INTEGRADO: botones + IMU (orientacion y pasos) + pantalla, los tres sistemas a la vez
//
// NO PROBADO EN LA PLACA todavia: hay que revisarlo y probarlo antes de ensenarlo.
//
// Que se ve: un recuadro con una bola gris que se mueve segun inclinas la placa (cabeceo y alabeo del IMU), con un rastro detras.
// Arriba, un contador de pasos (el IMU cuenta los pasos solo) y si el rastro esta puesto. Abajo, los fps y si el IMU responde.
// Por la consola (SWV) sale una linea por segundo con lo que ha hecho la app, la pantalla y el IMU.
//
// El boton A (el azul de la placa, PA0: es el unico que tiene pin ahora mismo):
//   - Pulsacion corta:  quita o pone el rastro de la bola.
//   - Pulsacion larga:  duerme la pantalla, o la despierta si estaba dormida. Dormida, la app deja de dibujar pero los pasos se siguen contando.
//   Ojo: una pulsacion larga dispara PRIMERO la corta (el evento Pulsacion sale al confirmarse el boton) y 800 ms despues la larga. Por eso la
//   lista de la larga empieza deshaciendo lo que ha hecho la corta (mirar ligarBotones).
//
// Lo que ensena cada sistema (los comentarios de abajo lo explican en el sitio):
//   BOTONES:  listas de ejecuciones ligadas a un evento, con Compartido<T> para pasar datos entre el despachador y la app.
//   IMU:      imuIniciar (en main), imuArrancar desde una tarea, imuObtenerUltima, imuPasos.
//   PANTALLA: el ciclo pedir frame / dibujar TODO / presentar; la actualizacion parcial (la hace sola la tarea de la pantalla);
//             movimiento que depende del TIEMPO y con pasos pequenos (por el tearing); ritmo adaptativo de fps; rastro con mezclarColores;
//             sprite con color transparente; reposo; pantallaEstado.
//
// Requisitos del montaje:
//   - IMU: SCL=PA8, SDA=PB4, con resistencias de 4,7k a 3V en SDA y SCL (ver la memoria del proyecto). Sin IMU el ejemplo funciona igual:
//     la bola se queda en el centro y abajo pone "sin IMU".
//   - Los ejes: no se ha comprobado como esta montado el sensor respecto a la pantalla. Si la bola va al reves, cambiar SIGNO_X o SIGNO_Y.
//   - Reposo: con BLK cableado a 3V (como esta ahora) la luz de fondo NO se apaga al dormir: la pantalla se queda en blanco. Para que se apague
//     de verdad hay que cablear BLK a PB7 (ver pantalla.cpp). El reposo tampoco se ha probado nunca en la placa.
//
// Para usarlo, desactivar test_pantalla_ciclo.cpp (ACTIVAR_TEST_PANTALLA_CICLO a 0): los dos dibujarian a la vez en la misma pantalla.
// Para desactivar este ejemplo, poner ACTIVAR_EJEMPLO_INTEGRADO a 0.
// No hay que tocar app.cpp: el fichero se registra solo (ver RegistroTest al final).
#define ACTIVAR_EJEMPLO_INTEGRADO 1

#if ACTIVAR_EJEMPLO_INTEGRADO

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include <math.h>
#include "foundation/priorities.h"
#include "foundation/shared.hpp"
#include "buttons.hpp"
#include "imu.hpp"
#include "pantalla.hpp"
#include "grafico.hpp"

namespace
    {
    // ---------------------------------------------------------------------------------------------------
    // (pend) Ajustes
    // ---------------------------------------------------------------------------------------------------

    // La tarea del IMU tarda unos 120 ms en dejar el sensor listo cuando arranca el scheduler: se espera antes de pedirle que muestree
    constexpr uint32_t ESPERA_INICIO_IMU_MS = 600;

    // Fps maximos de la app mientras la bola se mueve, y cuando esta quieta (1000 / fps, en milisegundos enteros: 120 sale 125 fps).
    // Mientras algo se mueve hacen falta muchos fps para que cada paso sea de 1 o 2 pixeles (asi casi no hay tearing). Quieto, un frame igual
    // al anterior no se manda a la pantalla pero dibujarlo y compararlo cuesta CPU, asi que se baja el ritmo
    constexpr uint32_t FPS_ANIMANDO = 120;
    constexpr uint32_t FPS_QUIETO = 10;
    constexpr uint32_t MS_RAPIDO_TRAS_MOVERSE = 300;     // despues de parar se sigue rapido un rato para que el rastro termine de asentarse

    // La inclinacion: con ANGULO_MAXIMO grados la bola llega al borde. El signo cambia el sentido (si va al reves, ponerlo a -1)
    constexpr float ANGULO_MAXIMO = 45.0f;
    constexpr float SIGNO_X = 1.0f;                      // la bola va en X segun el alabeo
    constexpr float SIGNO_Y = 1.0f;                      // y en Y segun el cabeceo

    // La bola no salta a donde apunta el IMU: se acerca a velocidad limitada (pixeles por segundo). Es el movimiento "en funcion del tiempo":
    // si suben los fps, el paso por frame baja solo. A 120 fps son 2 pixeles por frame como mucho
    constexpr float VELOCIDAD_MAXIMA = 240.0f;
    // El IMU tiembla un poco: el objetivo solo cambia si se aleja al menos esto (pixeles). Si no, la bola nunca se pararia y no se bajaria el ritmo
    constexpr float ZONA_MUERTA_PX = 1.0f;

    // El rastro: cuantas copias tenues hay detras de la bola y cada cuantos ms se guarda una posicion
    constexpr int ESTELA_COPIAS = 3;
    constexpr uint32_t ESTELA_INTERVALO_MS = 8;

    // El recuadro por donde se mueve la bola, y la bola
    constexpr int16_t CAMPO_X = 4;
    constexpr int16_t CAMPO_Y = 40;
    constexpr int16_t CAMPO_ANCHO = 120;
    constexpr int16_t CAMPO_ALTO = 106;
    constexpr int16_t DIAMETRO = 12;
    constexpr int16_t MARGEN = 2;
    constexpr float CENTRO_X = CAMPO_X + (CAMPO_ANCHO - DIAMETRO) / 2.0f;                  // esquina de arriba a la izquierda de la bola centrada
    constexpr float CENTRO_Y = CAMPO_Y + (CAMPO_ALTO - DIAMETRO) / 2.0f;
    constexpr float RECORRIDO_X = (CAMPO_ANCHO - DIAMETRO) / 2.0f - MARGEN;                // lo que se puede desplazar desde el centro
    constexpr float RECORRIDO_Y = (CAMPO_ALTO - DIAMETRO) / 2.0f - MARGEN;

    constexpr Pixel FONDO = Color::Blanco;
    constexpr Pixel FORMA = crearColor(80, 80, 80);      // gris oscuro: tiene menos contraste que el negro y el tearing se nota menos
    constexpr Pixel TEXTO = crearColor(40, 40, 40);
    constexpr Pixel BORDE = crearColor(150, 150, 150);

    // Una huella de 8x8 pixeles para el contador de pasos. Es un sprite: los pixeles del color transparente (magenta) no se dibujan
    constexpr Pixel t = COLOR_TRANSPARENTE;
    constexpr Pixel h = crearColor(40, 40, 40);
    const Pixel DATOS_HUELLA[8 * 8] =
        {
        t, t, h, h, h, t, t, t,
        t, h, h, h, h, h, t, t,
        t, h, h, h, h, h, t, t,
        t, h, h, h, h, h, t, t,
        t, t, h, h, h, t, t, t,
        t, t, t, t, t, t, t, t,
        t, t, h, h, h, t, t, t,
        t, t, t, h, t, t, t, t
        };
    const Sprite HUELLA = {8, 8, DATOS_HUELLA};

    // ---------------------------------------------------------------------------------------------------
    // (pend) Botones
    // ---------------------------------------------------------------------------------------------------
    // Estos dos valores los escribe el despachador de los botones (otra tarea) y los lee la app. Compartido<T> los protege: es la forma de
    // pasar datos entre tareas sin que se pisen a medias
    Compartido<bool> rastroActivo(true);
    Compartido<bool> reposoPedido(false);

    // Las funciones que ejecuta el despachador. Tienen que ser CORTAS y no bloquear: mientras una corre, no se atienden mas botones
    bool alternar(bool actual)
        {
        return !actual;
        }

    void aplicarReposo(bool dormir)
        {
        pantallaDormir(dormir);          // no espera: la tarea de la pantalla lo hace en cuanto pueda
        }

    // Una lista de ejecuciones se ejecuta en orden, de la primera a la ultima. crearEjecucionFunciones(funcion, donde guardar el resultado,
    // de donde sacar los parametros): aqui el resultado de alternar vuelve al mismo Compartido del que lee, asi que lo da la vuelta
    status_t ligarBotones()
        {
        // Corta: da la vuelta al rastro
        status_t estado = escribirBoton(EventoBoton::Pulsacion, Boton::A,
                                        {crearEjecucionFunciones(alternar, rastroActivo, rastroActivo)});
        if (estado != STATUS_OK)
            {
            return estado;
            }
        // Larga: 1) deshace el cambio de la corta (que ya se ejecuto al pulsar), 2) da la vuelta al reposo, 3) se lo dice a la pantalla.
        // La tercera lee el valor que dejo la segunda: asi se encadenan funciones sin variables sueltas
        return escribirBoton(EventoBoton::PulsacionLarga, Boton::A,
                             {crearEjecucionFunciones(alternar, rastroActivo, rastroActivo),
                              crearEjecucionFunciones(alternar, reposoPedido, reposoPedido),
                              crearEjecucionFunciones(aplicarReposo, reposoPedido)});
        }

    // ---------------------------------------------------------------------------------------------------
    // (pend) Dibujo
    // ---------------------------------------------------------------------------------------------------

    // Lo que hace falta saber para dibujar un frame. La app lo rellena y dibujarEscena solo dibuja
    struct DatosEscena
        {
        int16_t x, y;                          // la bola (esquina de arriba a la izquierda)
        int16_t estelaX[ESTELA_COPIAS];        // donde estuvo hace poco, de la mas reciente a la mas lejana
        int16_t estelaY[ESTELA_COPIAS];
        bool conRastro;
        bool hayImu;
        uint32_t pasos;
        uint32_t fps;
        };

    // Una bola de DIAMETRO pixeles con la esquina de arriba a la izquierda en (x, y)
    void dibujarBola(PrestamoFrame &frame, int16_t x, int16_t y, Pixel color)
        {
        // Un pixel esta dentro si su distancia al centro es como mucho el radio. Se compara el cuadrado de la distancia para no usar raices,
        // y se trabaja en medios pixeles para que el centro caiga entre pixeles y la bola salga simetrica con diametro par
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

    // Una imagen completa. La app dibuja SIEMPRE todo, desde cero: la tarea de la pantalla compara con lo que ya tiene y solo manda lo que cambia
    void dibujarEscena(PrestamoFrame &frame, const DatosEscena &d)
        {
        char texto[24];

        grafico::rellenar(frame, FONDO);
        grafico::texto(frame, "EJEMPLO STM32", 4, 4, TEXTO);

        grafico::copiar(frame, HUELLA, 4, 15);
        snprintf(texto, sizeof(texto), "pasos %lu", (unsigned long)d.pasos);
        grafico::texto(frame, texto, 16, 15, TEXTO);

        snprintf(texto, sizeof(texto), "rastro %s", d.conRastro ? "si" : "no");
        grafico::texto(frame, texto, 4, 27, TEXTO);

        grafico::rectangulo(frame, CAMPO_X, CAMPO_Y, CAMPO_ANCHO, CAMPO_ALTO, BORDE);

        // El rastro, de la copia mas lejana (la mas tenue) a la mas cercana, para que las cercanas queden encima. mezclarColores(desde, hasta,
        // cantidad) da una mezcla de dos colores: 0 es exactamente "desde" (el fondo) y 255 exactamente "hasta" (el color de la bola)
        if (d.conRastro)
            {
            for (int copia = ESTELA_COPIAS; copia >= 1; copia--)
                {
                uint8_t cantidad = static_cast<uint8_t>(255 * (ESTELA_COPIAS + 1 - copia) / (ESTELA_COPIAS + 1));
                dibujarBola(frame, d.estelaX[copia - 1], d.estelaY[copia - 1], mezclarColores(FONDO, FORMA, cantidad));
                }
            }
        dibujarBola(frame, d.x, d.y, FORMA);

        snprintf(texto, sizeof(texto), "fps %lu  %s", (unsigned long)d.fps, d.hayImu ? "IMU ok" : "sin IMU");
        grafico::texto(frame, texto, 4, 150, TEXTO);
        }

    // ---------------------------------------------------------------------------------------------------
    // (pend) La app
    // ---------------------------------------------------------------------------------------------------

    float limitar(float valor, float minimo, float maximo)
        {
        if (valor < minimo)
            {
            return minimo;
            }
        if (valor > maximo)
            {
            return maximo;
            }
        return valor;
        }

    // El ciclo de la app: (mirar botones e IMU) -> pedir un frame -> dibujar -> presentarlo -> esperar al siguiente
    void tareaEjemplo(void *)
        {
        // Esta tarea corre cuando el scheduler ya ha arrancado, y para entonces main ya ha llamado a botonesIniciar
        if (ligarBotones() != STATUS_OK)
            {
            Error_Handler();
            }

        // imuIniciar (en main) solo crea la tarea del IMU. Aqui se le pide que empiece a muestrear. Si el sensor no contesta no pasa nada grave:
        // imuObtenerUltima dara error y la bola se quedara en el centro
        vTaskDelay(pdMS_TO_TICKS(ESPERA_INICIO_IMU_MS));
        imuArrancar();

        float posX = CENTRO_X;
        float posY = CENTRO_Y;
        float objetivoX = CENTRO_X;
        float objetivoY = CENTRO_Y;
        int16_t x = static_cast<int16_t>(CENTRO_X + 0.5f);
        int16_t y = static_cast<int16_t>(CENTRO_Y + 0.5f);
        int16_t estelaX[ESTELA_COPIAS];
        int16_t estelaY[ESTELA_COPIAS];
        for (int i = 0; i < ESTELA_COPIAS; i++)
            {
            estelaX[i] = x;
            estelaY[i] = y;
            }

        uint32_t anteriorMs = HAL_GetTick();
        uint32_t ultimoMovimientoMs = anteriorMs;
        uint32_t ultimaEstelaMs = anteriorMs;
        TickType_t instanteAnterior = xTaskGetTickCount();

        // Medida de los fps y de lo que ha hecho cada sistema: cada segundo se calcula lo que ha pasado en ese segundo
        TickType_t inicioVentana = instanteAnterior;
        uint32_t framesVentana = 0;
        uint32_t fpsMedidos = 0;
        EstadoPantalla pantallaVentana = pantallaEstado();
        EstadoImu imuVentana = imuEstado();

        for (;;)
            {
            // Dormida: no se dibuja nada (la tarea de la pantalla tiraria los frames), se mira cada 100 ms si hay que despertar
            if (reposoPedido.leer())
                {
                vTaskDelay(pdMS_TO_TICKS(100));
                anteriorMs = HAL_GetTick();
                ultimoMovimientoMs = anteriorMs;           // al despertar, unos frames rapidos
                instanteAnterior = xTaskGetTickCount();    // para que vTaskDelayUntil no intente "recuperar" el tiempo dormido
                continue;
                }

            // Ritmo adaptativo: rapido mientras algo se mueve, lento cuando no. vTaskDelayUntil cuenta desde el instante anterior (no desde
            // ahora), asi lo que tarda en dibujar y mandar cuenta dentro del periodo y el ritmo no se va retrasando
            bool rapido = (HAL_GetTick() - ultimoMovimientoMs) < MS_RAPIDO_TRAS_MOVERSE;
            vTaskDelayUntil(&instanteAnterior, pdMS_TO_TICKS(1000 / (rapido ? FPS_ANIMANDO : FPS_QUIETO)));

            // El tiempo que ha pasado de verdad desde el frame anterior (con tope por si la tarea estuvo parada)
            uint32_t ahora = HAL_GetTick();
            float dt = limitar((ahora - anteriorMs) / 1000.0f, 0.0f, 0.1f);
            anteriorMs = ahora;

            // IMU: la ultima muestra. Da error si todavia no hay ninguna o tiene mas de 250 ms (no se esta muestreando)
            MuestraImu muestra;
            bool hayImu = (imuObtenerUltima(&muestra) == STATUS_OK);
            float nuevoObjetivoX = CENTRO_X;
            float nuevoObjetivoY = CENTRO_Y;
            if (hayImu)
                {
                nuevoObjetivoX = CENTRO_X + SIGNO_X * limitar(muestra.alabeo / ANGULO_MAXIMO, -1.0f, 1.0f) * RECORRIDO_X;
                nuevoObjetivoY = CENTRO_Y + SIGNO_Y * limitar(muestra.cabeceo / ANGULO_MAXIMO, -1.0f, 1.0f) * RECORRIDO_Y;
                }
            if (fabsf(nuevoObjetivoX - objetivoX) >= ZONA_MUERTA_PX)
                {
                objetivoX = nuevoObjetivoX;
                }
            if (fabsf(nuevoObjetivoY - objetivoY) >= ZONA_MUERTA_PX)
                {
                objetivoY = nuevoObjetivoY;
                }

            // La bola se acerca al objetivo, con un maximo de pixeles por segundo (por el tearing: pasos pequenos)
            float maximoPaso = VELOCIDAD_MAXIMA * dt;
            posX += limitar(objetivoX - posX, -maximoPaso, maximoPaso);
            posY += limitar(objetivoY - posY, -maximoPaso, maximoPaso);
            int16_t nuevaX = static_cast<int16_t>(posX + 0.5f);
            int16_t nuevaY = static_cast<int16_t>(posY + 0.5f);
            if (nuevaX != x || nuevaY != y)
                {
                ultimoMovimientoMs = ahora;
                }
            x = nuevaX;
            y = nuevaY;

            // El rastro: cada ESTELA_INTERVALO_MS se guarda la posicion y se desplazan las anteriores. Si va rapido las copias quedan
            // separadas y el rastro es largo; si esta quieta quedan todas debajo de la bola
            if (ahora - ultimaEstelaMs >= ESTELA_INTERVALO_MS)
                {
                for (int i = ESTELA_COPIAS - 1; i > 0; i--)
                    {
                    estelaX[i] = estelaX[i - 1];
                    estelaY[i] = estelaY[i - 1];
                    }
                estelaX[0] = x;
                estelaY[0] = y;
                ultimaEstelaMs = ahora;
                }

            // Si los dos frames estan ocupados (uno mandandose y otro esperando) se duerme AQUI hasta que la pantalla devuelva uno.
            // Por eso la app va siempre al ritmo de la pantalla sin hacer nada mas
            PrestamoFrame frame = pantallaObtener();
            if (!frame)
                {
                continue;
                }

            DatosEscena datos;
            datos.x = x;
            datos.y = y;
            for (int i = 0; i < ESTELA_COPIAS; i++)
                {
                datos.estelaX[i] = estelaX[i];
                datos.estelaY[i] = estelaY[i];
                }
            datos.conRastro = rastroActivo.leer();
            datos.hayImu = hayImu;
            datos.pasos = imuPasos();       // siempre responde, aunque no haya muestra reciente
            datos.fps = fpsMedidos;
            dibujarEscena(frame, datos);
            frame.presentar();              // el frame pasa a la pantalla y "frame" queda vacio
            framesVentana++;

            // Cada segundo: fps de la app, lo que ha hecho la pantalla en ese tiempo y lo que ha hecho el IMU
            TickType_t ahoraTicks = xTaskGetTickCount();
            TickType_t transcurrido = ahoraTicks - inicioVentana;
            if (transcurrido >= pdMS_TO_TICKS(1000))
                {
                uint32_t milisegundos = transcurrido * 1000 / configTICK_RATE_HZ;
                fpsMedidos = (framesVentana * 1000 + milisegundos / 2) / milisegundos;    // redondeado
                EstadoPantalla pantalla = pantallaEstado();
                EstadoImu imu = imuEstado();
                printf("APP: %lu fps | pantalla: %lu enviados, %lu sin cambios, %lu descartados, %lu errores | IMU: %lu muestras, %lu perdidas | pasos %lu\n",
                       (unsigned long)fpsMedidos,
                       (unsigned long)(pantalla.framesEnviados - pantallaVentana.framesEnviados),
                       (unsigned long)(pantalla.framesSinCambios - pantallaVentana.framesSinCambios),
                       (unsigned long)(pantalla.framesDescartados - pantallaVentana.framesDescartados),
                       (unsigned long)(pantalla.erroresEnvio - pantallaVentana.erroresEnvio),
                       (unsigned long)(imu.numMuestras - imuVentana.numMuestras),
                       (unsigned long)(imu.muestrasPerdidas - imuVentana.muestrasPerdidas),
                       (unsigned long)imuPasos());
                pantallaVentana = pantalla;
                imuVentana = imu;
                inicioVentana = ahoraTicks;
                framesVentana = 0;
                }
            }
        }

    // Objeto global: su constructor corre antes de main() y crea la tarea,
    // asi app.cpp no necesita ninguna linea para este ejemplo
    struct RegistroTest
        {
        RegistroTest()
            {
            if (xTaskCreate(tareaEjemplo, "ejemplo", 1024, nullptr, TASK_PRIO_APP, nullptr) != pdPASS)
                {
                Error_Handler();
                }
            }
        };

    RegistroTest registroTest;
    }

#endif /* ACTIVAR_EJEMPLO_INTEGRADO */
