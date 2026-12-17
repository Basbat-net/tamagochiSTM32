// 1 = test activado, 0 = desactivado. Solo uno de los que dibujan en la pantalla puede estar a 1
#define ACTIVAR_TEST_BOTON_AZUL 0   // (pend) paso 4: puesto a 0 porque reconfigura PA0 y rompe el EXTI

// TEST DE HARDWARE: boton azul (PA0) -> parpadeo del led verde (LD4, PD12)
//
//   Pulsacion corta : al soltar, el led parpadea LENTO,  ITERACIONES_CORTA veces
//   Pulsacion larga : al llegar a TICKS_PULSACION_LARGA, parpadea 3 veces mas RAPIDO
//                     y 3 veces mas veces
//
// Una iteracion = led encendido medio periodo + apagado medio periodo.
// No hay que tocar app.cpp: el fichero se registra solo (ver RegistroTest al final).
// Para desactivarlo, poner ACTIVAR_TEST_BOTON_AZUL a 0.

#if ACTIVAR_TEST_BOTON_AZUL

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "rtos/prioridades.h"
#include "botones.hpp"

namespace
    {
    constexpr uint32_t MEDIO_PERIODO_LENTO_MS  = 500;
    constexpr uint32_t MEDIO_PERIODO_RAPIDO_MS = MEDIO_PERIODO_LENTO_MS / 3;
    constexpr uint8_t  ITERACIONES_CORTA = 5;
    constexpr uint8_t  ITERACIONES_LARGA = ITERACIONES_CORTA * 3;

    // Parpadeo que avanza 1 ms por llamada, sin bloquear
    struct Parpadeo
        {
        uint8_t  iteracionesRestantes;
        uint32_t medioPeriodoMs;
        uint32_t msTranscurridos;
        bool     encendido;

        // Empieza una secuencia nueva (si habia otra en marcha, se descarta)
        void iniciar(uint8_t iteraciones, uint32_t medioPeriodo)
            {
            iteracionesRestantes = iteraciones;
            medioPeriodoMs = medioPeriodo;
            msTranscurridos = 0;
            encendido = true;
            HAL_GPIO_WritePin(LD4_GPIO_Port, LD4_Pin, GPIO_PIN_SET);
            }

        // Llamar una vez por milisegundo
        void actualizar()
            {
            if (iteracionesRestantes == 0)
                {
                return;
                }

            msTranscurridos++;
            if (msTranscurridos < medioPeriodoMs)
                {
                return;
                }
            msTranscurridos = 0;

            if (encendido)
                {
                encendido = false;
                HAL_GPIO_WritePin(LD4_GPIO_Port, LD4_Pin, GPIO_PIN_RESET);
                }
            else
                {
                iteracionesRestantes--;
                if (iteracionesRestantes > 0)
                    {
                    encendido = true;
                    HAL_GPIO_WritePin(LD4_GPIO_Port, LD4_Pin, GPIO_PIN_SET);
                    }
                }
            }
        };

    bool botonPulsado()
        {
        return HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET;
        }

    void tareaTest(void *)
        {
        // PA0 como entrada (el boton azul de la Discovery es activo en alto)
        __HAL_RCC_GPIOA_CLK_ENABLE();
        GPIO_InitTypeDef pin = {};
        pin.Pin = GPIO_PIN_0;
        pin.Mode = GPIO_MODE_INPUT;
        pin.Pull = GPIO_PULLDOWN;
        HAL_GPIO_Init(GPIOA, &pin);

        AntirreboteBoton boton;
        boton.iniciar();

        Parpadeo parpadeo = {};
        bool largaEnEstaPulsacion = false;

        TickType_t despertar = xTaskGetTickCount();
        while (true)
            {
            vTaskDelayUntil(&despertar, pdMS_TO_TICKS(1));

            switch (boton.actualizar(botonPulsado()))
                {
                case EventoBoton::Pulsacion:
                    largaEnEstaPulsacion = false;
                    break;

                case EventoBoton::PulsacionLarga:
                    largaEnEstaPulsacion = true;
                    parpadeo.iniciar(ITERACIONES_LARGA, MEDIO_PERIODO_RAPIDO_MS);
                    break;

                case EventoBoton::Liberacion:
                    if (!largaEnEstaPulsacion)
                        {
                        parpadeo.iniciar(ITERACIONES_CORTA, MEDIO_PERIODO_LENTO_MS);
                        }
                    break;

                default:
                    break;
                }

            parpadeo.actualizar();
            }
        }

    // Objeto global: su constructor corre antes de main() y crea la tarea,
    // asi app.cpp no necesita ninguna linea para este test.
    struct RegistroTest
        {
        RegistroTest()
            {
            if (xTaskCreate(tareaTest, "testBoton", 256, nullptr, TASK_PRIO_APP, nullptr) != pdPASS)
                {
                Error_Handler();
                }
            }
        };

    RegistroTest registroTest;
    }

#endif /* ACTIVAR_TEST_BOTON_AZUL */
