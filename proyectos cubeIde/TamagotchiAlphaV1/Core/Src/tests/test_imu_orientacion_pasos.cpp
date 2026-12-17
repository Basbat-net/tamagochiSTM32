// 1 = test activado, 0 = desactivado. Solo uno de los que dibujan en la pantalla puede estar a 1
#define ACTIVAR_TEST_IMU_ORIENTACION 0

// TEST DE HARDWARE: orientacion (cabeceo y alabeo) y pasos del IMU
//
// No hay que tocar app.cpp: el fichero se registra solo (ver RegistroTest al final).
// Para desactivarlo, poner ACTIVAR_TEST_IMU_ORIENTACION a 0.
// Desactivar tambien test_imu_conexion.cpp (los dos llaman a imuArrancar y comparten la consola).
//
// Salida por SWV (ITM), una linea cada 200 ms:
//   cabeceo / alabeo (grados), pasos, |acel| en g (1.00 en reposo), muestras, perdidas, errores
// Cada vez que se cuenta un paso: el led verde (PD12) cambia de estado y se imprime "PASO n".
//
// Convenio de ejes (de imu.hpp), sensor plano sobre la mesa:
//   alabeo  positivo cuando acelY es positivo  (inclinar hacia el lado +Y)
//   cabeceo positivo cuando acelX es negativo  (inclinar hacia el lado -X)
//   plano: cabeceo = 0, alabeo = 0. No hay guinada (no hay magnetometro).
//
// PRUEBAS SUGERIDAS (ver la guia en la respuesta):
//   1. Plano e inmovil 10 s: angulos cerca de 0 y que no se muevan (deriva), pasos = 0
//   2. Inclinar 90 grados hacia cada lado y volver: angulos hasta +-90, vuelve a 0
//   3. Girar rapido y volver: el filtro no debe quedarse desviado
//   4. Agitar sin andar: mira si cuenta pasos de mas
//   5. Andar N pasos (con la placa en la mano o el bolsillo): comparar con "PASOS"

// 1 = ademas imprime una linea CSV por muestra (a 50 Hz) para afinar los umbrales del detector de pasos.
// Es mucha salida: con el SWV a veces pierde lineas. Dejar a 0 salvo para afinar.
#define SALIDA_CSV_MUESTRAS 0

#if ACTIVAR_TEST_IMU_ORIENTACION

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include <math.h>
#include "rtos/prioridades.h"
#include "imu.hpp"

namespace
    {
    constexpr uint32_t ESPERA_INICIO_MS = 600;       // la tarea del IMU tarda ~120 ms en iniciar el sensor
    constexpr uint32_t PERIODO_BUCLE_MS = 20;        // 50 Hz: mira si hay pasos nuevos
    constexpr uint32_t PERIODO_IMPRESION_MS = 200;
    constexpr uint32_t CUENTA_ATRAS_S = 3;           // tiempo para dejar la placa quieta antes de poner los pasos a 0

    void ponerLed(uint16_t pin, bool encendido)
        {
        HAL_GPIO_WritePin(GPIOD, pin, encendido ? GPIO_PIN_SET : GPIO_PIN_RESET);
        }

    void tareaTestOrientacion(void *)
        {
        vTaskDelay(pdMS_TO_TICKS(ESPERA_INICIO_MS));

        EstadoImu estado = imuEstado();
        if (!estado.sensorListo)
            {
            printf("TEST: el IMU no esta listo (error %d). Hacer antes el test de conexion\n", (int)estado.ultimoError);
            ponerLed(GPIO_PIN_14, true);   // rojo
            vTaskDelete(nullptr);
            return;
            }

        if (imuArrancar() != STATUS_OK)
            {
            printf("TEST: imuArrancar fallo\n");
            ponerLed(GPIO_PIN_14, true);
            vTaskDelete(nullptr);
            return;
            }

        printf("TEST: dejar la placa PLANA E INMOVIL durante %lu s...\n", (unsigned long)CUENTA_ATRAS_S);
        vTaskDelay(pdMS_TO_TICKS(CUENTA_ATRAS_S * 1000));
        imuPasosReiniciar();
        vTaskDelay(pdMS_TO_TICKS(100));   // la tarea del IMU atiende el reinicio
        printf("TEST: en marcha. Pasos a %lu\n", (unsigned long)imuPasos());
#if SALIDA_CSV_MUESTRAS
        printf("CSV: secuencia,acelX,acelY,acelZ,magnitud,giroX,giroY,giroZ,cabeceo,alabeo,pasos\n");
#endif

        uint32_t pasosAnteriores = imuPasos();
        uint32_t secuenciaAnterior = 0;
        bool ledPaso = false;
        uint32_t msDesdeImpresion = 0;
        float picoMagnitud = 0.0f;       // el mayor |acel| desde la ultima linea: ayuda a ver si los pasos superan el umbral

        for (;;)
            {
            MuestraImu m;
            bool hayMuestra = (imuObtenerUltima(&m) == STATUS_OK);
            if (hayMuestra)
                {
                float magnitud = sqrtf(m.acelX * m.acelX + m.acelY * m.acelY + m.acelZ * m.acelZ);
                if (magnitud > picoMagnitud)
                    {
                    picoMagnitud = magnitud;
                    }
#if SALIDA_CSV_MUESTRAS
                if (m.secuencia != secuenciaAnterior)
                    {
                    printf("CSV: %lu,%.3f,%.3f,%.3f,%.3f,%.1f,%.1f,%.1f,%.1f,%.1f,%lu\n",
                           (unsigned long)m.secuencia, m.acelX, m.acelY, m.acelZ, magnitud,
                           m.giroX, m.giroY, m.giroZ, m.cabeceo, m.alabeo, (unsigned long)m.pasos);
                    }
#endif
                secuenciaAnterior = m.secuencia;
                }

            // Paso nuevo: parpadeo y aviso inmediato
            uint32_t pasos = imuPasos();
            if (pasos != pasosAnteriores)
                {
                ledPaso = !ledPaso;
                ponerLed(GPIO_PIN_12, ledPaso);
                printf("PASO %lu\n", (unsigned long)pasos);
                pasosAnteriores = pasos;
                }

            msDesdeImpresion += PERIODO_BUCLE_MS;
            if (msDesdeImpresion >= PERIODO_IMPRESION_MS)
                {
                msDesdeImpresion = 0;
                estado = imuEstado();
                if (hayMuestra)
                    {
                    printf("cabeceo %6.1f  alabeo %6.1f | pasos %lu | |acel| pico %.2f g | muestras %lu perdidas %lu errores %lu\n",
                           m.cabeceo, m.alabeo, (unsigned long)pasos, picoMagnitud,
                           (unsigned long)estado.numMuestras, (unsigned long)estado.muestrasPerdidas,
                           (unsigned long)estado.numErrores);
                    }
                else
                    {
                    printf("sin muestra reciente (errores %lu, ultimoError %d)\n",
                           (unsigned long)estado.numErrores, (int)estado.ultimoError);
                    }
                picoMagnitud = 0.0f;
                }

            vTaskDelay(pdMS_TO_TICKS(PERIODO_BUCLE_MS));
            }
        }

    // Objeto global: su constructor corre antes de main() y crea la tarea,
    // asi app.cpp no necesita ninguna linea para este test
    struct RegistroTest
        {
        RegistroTest()
            {
            if (xTaskCreate(tareaTestOrientacion, "testOrient", 1024, nullptr, TASK_PRIO_APP, nullptr) != pdPASS)
                {
                Error_Handler();
                }
            }
        };

    RegistroTest registroTest;
    }

#endif /* ACTIVAR_TEST_IMU_ORIENTACION */
