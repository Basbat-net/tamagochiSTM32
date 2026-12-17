#include "main.h"
#include "botones.hpp"   // (pend) paso 4
#include "imu.hpp"       // (pend) paso 5
#include "pantalla.hpp"  // (pend) paso 5 de la pantalla

// El callback que ocurre cuando hace overflow el TIM11, IMPORTANTEEEE
extern "C" void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
    {

	// El sampler de HAL
    if (htim->Instance == TIM11)    // HAL timebase (1 kHz)
        {
        HAL_IncTick();
        return;
        }

    // El muestreo del sampler de los botones
    if (htim->Instance == TIM10)    // Muestreo de los botones (1 kHz)
        {
        botonesMuestrearDesdeISR();
        return;
        }

    // (pend) paso 6: el muestreo de la IMU (50 Hz)
    if (htim->Instance == TIM9)
        {
        imuMuestreoDesdeISR();
        return;
        }
    }

// Esto en HAL hay que sobreescribirlo asi que solamente declaramos el pin y le metemos nuestro handler de interrupciones
extern "C" void HAL_GPIO_EXTI_Callback(uint16_t pin)
    {
    (void)pin;
    botonesBordeDesdeISR();
    }


// Los avisos de I2C, solo hay un I2C en  el proyecto asi que te da igual saber cual es porqeu sabes que es de la imu
// La lectura ha acabado bien
extern "C" void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *hi2c)
    {
    (void)hi2c;
    imuLecturaCompletaDesdeISR();
    }

// Fallo del bus (sin respuesta, perdida de arbitraje, error del DMA...)
extern "C" void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
    {
    (void)hi2c;
    imuErrorBusDesdeISR();
    }


// (pend) paso 5 de la pantalla: los avisos del SPI2. Solo hay un SPI con DMA en el proyecto (el de la pantalla)
// El DMA ha acabado de mandar el frame
extern "C" void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
    {
    (void)hspi;
    pantallaEnvioCompletoDesdeISR();
    }

// Fallo en el SPI o en su DMA
extern "C" void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi)
    {
    (void)hspi;
    pantallaErrorEnvioDesdeISR();
    }
