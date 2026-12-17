// 1 = test activado, 0 = desactivado. Solo uno de los que dibujan en la pantalla puede estar a 1
#define ACTIVAR_TEST_IMU_CONEXION 0

// TEST DE HARDWARE: conexion con el IMU (MPU6050 por I2C3)
//
// No hay que tocar app.cpp: el fichero se registra solo (ver RegistroTest al final).
// Usa lo que ya hace main: imuIniciar() crea la tarea del IMU, y esa tarea inicia el sensor
// al arrancar el scheduler. Este test solo espera y mira imuEstado() (no toca el I2C a la vez).
//
// Resultado en los leds de la placa:
//   Verde (PD12) fijo  : el sensor contesto y quedo configurado (sensorListo)
//   Azul  (PD15) fijo  : ademas llegan muestras de verdad (acelerometro leido)
//   Rojo  (PD14) fijo  : el sensor NO contesta (revisar cableado, pull-ups, AD0, alimentacion)
//   Naranja (PD13) fijo: contesta pero WHO_AM_I no es 0x68 (clon o direccion rara; puede funcionar igual)
//
// Tambien saca los datos por printf (ITM/SWV): quienSoy, errores y una muestra cada 500 ms.
// Para desactivarlo, poner ACTIVAR_TEST_IMU_CONEXION a 0.

#if ACTIVAR_TEST_IMU_CONEXION

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "rtos/prioridades.h"
#include "imu.hpp"

extern "C" I2C_HandleTypeDef hi2cImu;   // definido en imu.cpp

namespace
    {
    constexpr uint32_t ESPERA_INICIO_MS = 500;     // la tarea del IMU tarda unos 120 ms en iniciar el sensor
    constexpr uint32_t ESPERA_MUESTRAS_MS = 300;   // tiempo para que lleguen muestras tras imuArrancar

    void ponerLed(uint16_t pin, bool encendido)
        {
        HAL_GPIO_WritePin(GPIOD, pin, encendido ? GPIO_PIN_SET : GPIO_PIN_RESET);
        }

    // ================= DIAGNOSTICO PROFUNDO (solo si el sensor no contesta) =================
    // Los pines deben coincidir con PIN_SCL / PIN_SDA de imu.cpp (PA8 y PB4)
    struct Linea
        {
        GPIO_TypeDef *puerto;
        uint16_t pin;
        };
    const Linea LINEA_SCL = {GPIOA, GPIO_PIN_8};
    const Linea LINEA_SDA = {GPIOB, GPIO_PIN_4};

    // Open-drain "a mano": escribir 1 suelta la linea, escribir 0 la baja
    void lineaConfigurar(Linea l, uint32_t pull)
        {
        GPIO_InitTypeDef p = {};
        p.Pin = l.pin;
        p.Mode = GPIO_MODE_OUTPUT_OD;
        p.Pull = pull;
        p.Speed = GPIO_SPEED_FREQ_LOW;
        HAL_GPIO_Init(l.puerto, &p);
        l.puerto->BSRR = l.pin;
        }
    void lineaSoltar(Linea l) { l.puerto->BSRR = l.pin; }
    void lineaBajar(Linea l)  { l.puerto->BSRR = (uint32_t)l.pin << 16; }
    bool lineaLeer(Linea l)   { return (l.puerto->IDR & l.pin) != 0; }

    // Medio periodo de unos 5 us (100 kHz), con el contador de ciclos del nucleo (96 MHz)
    void retardo()
        {
        uint32_t t = DWT->CYCCNT;
        while ((DWT->CYCCNT - t) < 480)
            {
            }
        }

    // Ciclos que tarda la linea en subir tras soltarla (0xFFFFFFFF = no sube)
    uint32_t ciclosSubida(Linea l)
        {
        lineaBajar(l);
        retardo();
        uint32_t t = DWT->CYCCNT;
        lineaSoltar(l);
        while (!lineaLeer(l))
            {
            if ((DWT->CYCCNT - t) > 96000)   // 1 ms
                {
                return 0xFFFFFFFFu;
                }
            }
        return DWT->CYCCNT - t;
        }

    // Manda START + direccion (escritura) + lee el ACK + STOP, moviendo los pines a mano. true = alguien contesto
    bool bitbangDireccion(Linea scl, Linea sda, uint8_t dir7)
        {
        lineaSoltar(sda); lineaSoltar(scl); retardo();
        lineaBajar(sda); retardo(); lineaBajar(scl); retardo();           // START
        uint8_t byte = (uint8_t)(dir7 << 1);
        for (int i = 7; i >= 0; i--)
            {
            if ((byte >> i) & 1) { lineaSoltar(sda); } else { lineaBajar(sda); }
            retardo(); lineaSoltar(scl); retardo(); lineaBajar(scl); retardo();
            }
        lineaSoltar(sda); retardo(); lineaSoltar(scl); retardo();         // noveno pulso: ACK
        bool ack = !lineaLeer(sda);
        lineaBajar(scl); retardo();
        lineaBajar(sda); retardo(); lineaSoltar(scl); retardo(); lineaSoltar(sda); retardo();   // STOP
        return ack;
        }

    // Escaneo a mano de todas las direcciones. Devuelve cuantas contestan
    uint8_t bitbangEscaneo(Linea scl, Linea sda, const char *nombre)
        {
        uint8_t n = 0;
        for (uint8_t dir = 1; dir < 120; dir++)
            {
            if (bitbangDireccion(scl, sda, dir))
                {
                printf("  [%s] contesta 0x%02X\n", nombre, dir);
                n++;
                }
            }
        printf("  [%s] %u direcciones contestan\n", nombre, n);
        return n;
        }

    void diagnosticoProfundo()
        {
        printf("\n===== DIAGNOSTICO PROFUNDO =====\n");

        // --- A. Configuracion del chip: lo que dejo el codigo (el I2C ya esta iniciado) ---
        printf("A. Config: I2C3 reloj=%d  PA8 modo=%lu (2=AF) AF=%lu (4=I2C3)  PB4 modo=%lu (2=AF) AF=%lu (9=I2C3)\n",
               (int)((RCC->APB1ENR >> 23) & 1),
               (unsigned long)((GPIOA->MODER >> 16) & 3), (unsigned long)(GPIOA->AFR[1] & 0xF),
               (unsigned long)((GPIOB->MODER >> 8) & 3), (unsigned long)((GPIOB->AFR[0] >> 16) & 0xF));
        printf("   I2C3: CR1=0x%04lX CR2=0x%04lX CCR=0x%04lX TRISE=%lu SR1=0x%04lX SR2=0x%04lX ErrorCode=0x%02lX\n",
               (unsigned long)I2C3->CR1, (unsigned long)I2C3->CR2, (unsigned long)I2C3->CCR,
               (unsigned long)I2C3->TRISE, (unsigned long)I2C3->SR1, (unsigned long)I2C3->SR2,
               (unsigned long)hi2cImu.ErrorCode);
        printf("   (esperado: CR2 = 24 por APB1 24 MHz; SR1 bit10 = AF = no hubo ACK)\n");

        // Contador de ciclos para los retardos
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

        // --- B. Niveles en reposo SIN pull-up interno: solo hay 1 si hay pull-up externo ---
        lineaConfigurar(LINEA_SCL, GPIO_NOPULL);
        lineaConfigurar(LINEA_SDA, GPIO_NOPULL);
        retardo();
        bool sclAlta = lineaLeer(LINEA_SCL);
        bool sdaAlta = lineaLeer(LINEA_SDA);
        printf("B. Reposo sin pull-up interno: SCL=%d SDA=%d (1 = hay pull-up externo, 0 = no hay o esta pegada a GND)\n", sclAlta, sdaAlta);

        // --- C. Cada linea: se puede bajar? sube sola? arrastra a la otra (cortocircuito)? ---
        lineaBajar(LINEA_SCL); retardo();
        bool sclBaja = !lineaLeer(LINEA_SCL);
        bool sdaArrastrada = sdaAlta && !lineaLeer(LINEA_SDA);   // solo vale si SDA estaba alta antes
        lineaSoltar(LINEA_SCL);
        lineaBajar(LINEA_SDA); retardo();
        bool sdaBaja = !lineaLeer(LINEA_SDA);
        bool sclArrastrada = sclAlta && !lineaLeer(LINEA_SCL);   // solo vale si SCL estaba alta antes
        lineaSoltar(LINEA_SDA);
        printf("C. Bajar SCL: baja=%d arrastra SDA=%d | Bajar SDA: baja=%d arrastra SCL=%d (arrastra=1 => SDA y SCL unidas)\n",
               sclBaja, sdaArrastrada, sdaBaja, sclArrastrada);

        // Tiempo de subida (con el pull-up interno de ~40k habra mas; con uno externo de 4.7k, menos de 1 us)
        lineaConfigurar(LINEA_SCL, GPIO_NOPULL);
        lineaConfigurar(LINEA_SDA, GPIO_NOPULL);
        uint32_t subidaScl = ciclosSubida(LINEA_SCL);
        uint32_t subidaSda = ciclosSubida(LINEA_SDA);
        printf("   Subida (ciclos a 96 MHz, 96 = 1 us): SCL=%lu SDA=%lu (4294967295 = no sube)\n",
               (unsigned long)subidaScl, (unsigned long)subidaSda);

        // --- D. Escaneo moviendo los pines a mano (sin el periferico I2C) ---
        lineaConfigurar(LINEA_SCL, GPIO_PULLUP);
        lineaConfigurar(LINEA_SDA, GPIO_PULLUP);
        printf("D. Escaneo a mano, orientacion normal (SCL=PA8, SDA=PB4):\n");
        uint8_t normal = bitbangEscaneo(LINEA_SCL, LINEA_SDA, "normal");
        printf("   Escaneo a mano con los cables CRUZADOS (SCL=PB4, SDA=PA8):\n");
        uint8_t cruzado = bitbangEscaneo(LINEA_SDA, LINEA_SCL, "cruzado");

        // --- Conclusion ---
        printf("\n===== CONCLUSION =====\n");
        if (!sclBaja || !sdaBaja)
            {
            printf("- Una linea no baja ni siquiera cuando la fuerza el STM32: pin mal configurado, o la linea esta forzada a 3.3 V por otra cosa (otro uso de ese pin en la placa).\n");
            }
        if (sdaArrastrada || sclArrastrada)
            {
            printf("- SDA y SCL estan UNIDAS entre si (cortocircuito o cables juntos). Separarlas.\n");
            }
        if (!sclAlta || !sdaAlta)
            {
            printf("- Sin pull-up interno una linea lee 0: no hay pull-up externo en %s%s. Con el interno (~40k) a 400 kHz puede ir justo; el modulo deberia traer pull-ups o hay que poner 4.7k a 3.3 V.\n",
                   sclAlta ? "" : "SCL ", sdaAlta ? "" : "SDA");
            }
        if (subidaScl == 0xFFFFFFFFu || subidaSda == 0xFFFFFFFFu)
            {
            printf("- Una linea no vuelve a subir al soltarla: esta pegada a GND o sin pull-up.\n");
            }
        if (normal > 0 && normal < 20)
            {
            printf("- A MANO contesta un dispositivo en la orientacion normal: el cableado esta bien y el fallo esta en la config del periferico I2C (revisar la linea A de arriba).\n");
            }
        else if (cruzado > 0 && cruzado < 20)
            {
            printf("- Contesta con los cables CRUZADOS: SDA y SCL estan al reves. Intercambiar los dos cables (o los pines en imu.cpp).\n");
            }
        else if (normal >= 20 || cruzado >= 20)
            {
            printf("- Contestan casi todas las direcciones: la linea SDA esta atascada a 0 (ACK falso). Revisar cortos, o que no haya otra cosa en ese pin.\n");
            }
        else
            {
            printf("- Nada contesta ni a mano ni cruzado. El bus esta bien (si no salio ningun aviso arriba), asi que el fallo esta en el modulo: no llega al chip (cables o pines del modulo mal), el chip no esta alimentado bien (probar con 5 V en VCC si es GY-521), esta roto, o los pines de la placa no son los que crees.\n");
            }
        printf("================================\n");

        // --- Monitor en vivo: pines sin pull-up interno, imprime cada vez que cambia el nivel ---
        // Hacer con la placa en marcha: desenchufar/enchufar los cables, tocar un cable de GND a SDA o SCL,
        // quitar y poner la alimentacion del modulo. Si el nivel no cambia como se espera, ahi se pierde la senal.
        lineaConfigurar(LINEA_SCL, GPIO_NOPULL);
        lineaConfigurar(LINEA_SDA, GPIO_NOPULL);
        printf("MONITOR (NOPULL): SCL=PA8 SDA=PB4. Modulo conectado y alimentado debe dar SCL=1 SDA=1\n");
        int ultimaScl = -1;
        int ultimaSda = -1;
        for (;;)
            {
            int scl = lineaLeer(LINEA_SCL);
            int sda = lineaLeer(LINEA_SDA);
            if (scl != ultimaScl || sda != ultimaSda)
                {
                printf("[%lu ms] SCL=%d SDA=%d\n", (unsigned long)HAL_GetTick(), scl, sda);
                ultimaScl = scl;
                ultimaSda = sda;
                }
            vTaskDelay(pdMS_TO_TICKS(20));
            }
        }

    void tareaTestImu(void *)
        {
        vTaskDelay(pdMS_TO_TICKS(ESPERA_INICIO_MS));

        EstadoImu estado = imuEstado();
        printf("IMU: sensorListo=%d quienSoy=0x%02X ultimoError=%d numErrores=%lu\n",
               estado.sensorListo, estado.quienSoy, (int)estado.ultimoError, (unsigned long)estado.numErrores);

        if (!estado.sensorListo)
            {
            printf("IMU: NO CONTESTA (error %d). Revisar SDA/SCL, pull-ups, VCC, GND y AD0\n", (int)estado.ultimoError);
            ponerLed(GPIO_PIN_14, true);   // rojo

            // Escaneo de todas las direcciones: dice si algo contesta en otra direccion.
            // El I2C ya esta iniciado (imuIniciarSensor lo hace antes de leer WHO_AM_I).
            // Si no sale nada, el STM32 no ve ningun dispositivo en el bus.
            uint8_t encontrados = 0;
            for (uint8_t dir = 1; dir < 128; dir++)
                {
                if (HAL_I2C_IsDeviceReady(&hi2cImu, dir << 1, 2, 5) == HAL_OK)
                    {
                    printf("ESCANEO: contesta la direccion 0x%02X\n", dir);
                    encontrados++;
                    }
                }
            printf("ESCANEO: %u dispositivos. I2C SR2=0x%04lX (bit1 BUSY)\n",
                   encontrados, (unsigned long)hi2cImu.Instance->SR2);

            diagnosticoProfundo();
            vTaskDelete(nullptr);
            return;
            }

        ponerLed(GPIO_PIN_12, true);       // verde: contesta
        if (estado.quienSoy != QUIEN_SOY_ESPERADO)
            {
            printf("IMU: WHO_AM_I = 0x%02X (se esperaba 0x%02X)\n", estado.quienSoy, QUIEN_SOY_ESPERADO);
            ponerLed(GPIO_PIN_13, true);   // naranja
            }

        // Comprobar que tambien llegan datos
        imuArrancar();
        vTaskDelay(pdMS_TO_TICKS(ESPERA_MUESTRAS_MS));

        MuestraImu muestra;
        if (imuObtenerUltima(&muestra) == STATUS_OK)
            {
            ponerLed(GPIO_PIN_15, true);   // azul: hay datos
            }
        else
            {
            printf("IMU: contesta pero no llegan muestras\n");
            }

        // Una linea cada 500 ms. Con el sensor plano: acelZ cerca de 1.0 g y los giros cerca de 0
        for (;;)
            {
            estado = imuEstado();
            if (imuObtenerUltima(&muestra) == STATUS_OK)
                {
                printf("acel %.2f %.2f %.2f g | giro %.1f %.1f %.1f dps | %.1f C | muestras=%lu perdidas=%lu errores=%lu\n",
                       muestra.acelX, muestra.acelY, muestra.acelZ,
                       muestra.giroX, muestra.giroY, muestra.giroZ, muestra.tempC,
                       (unsigned long)estado.numMuestras, (unsigned long)estado.muestrasPerdidas,
                       (unsigned long)estado.numErrores);
                }
            else
                {
                printf("sin muestra reciente (errores=%lu)\n", (unsigned long)estado.numErrores);
                }
            vTaskDelay(pdMS_TO_TICKS(500));
            }
        }

    // Objeto global: su constructor corre antes de main() y crea la tarea,
    // asi app.cpp no necesita ninguna linea para este test
    struct RegistroTest
        {
        RegistroTest()
            {
            if (xTaskCreate(tareaTestImu, "testImu", 1024, nullptr, TASK_PRIO_APP, nullptr) != pdPASS)
                {
                Error_Handler();
                }
            }
        };

    RegistroTest registroTest;
    }

#endif /* ACTIVAR_TEST_IMU_CONEXION */
