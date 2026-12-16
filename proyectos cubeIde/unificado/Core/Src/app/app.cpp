#include "main.h"
#include "gpio.h"
#include "usuario.hpp"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "botones.hpp"
#include "imu.hpp"   // (pend) paso 8
#include "pantalla.hpp"   // (pend) paso 6 de la pantalla
// #include <cmath>   // solo lo usa consoleOut (comentado)
// esto es una prueba


// NO TOCAR INICIO
// Hace falta para que el print funcione
extern "C" int __io_putchar(int ch)
    {
    ITM_SendChar(ch);
    return ch;
    }
// NO TOCAR FINAL

// Configs de los relojes (no se lo miro luego)
void SystemClock_Config(void)
    {
    // COSAS NO TOCAR INICIO
    RCC_OscInitTypeDef RCC_OscInitStruct = {};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 4;
    RCC_OscInitStruct.PLL.PLLN = 192;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
    RCC_OscInitStruct.PLL.PLLQ = 8;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
        {
        Error_Handler();
        }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
    |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
        {
        Error_Handler();
        }
    // COSAS NO TOCAR FINAL
    }

// Para cuando saltan errores ver que hacer
void Error_Handler(void)
    {
    __disable_irq();  //NO TOCAR (para todo)
    while (1)
        {
        }
    }

/*
void consoleOut(const char *text, bool timestamp = false, float value = NAN,
int decimals = 6)
	{
	if (text != NULL)
		{
		if (timestamp)
			{
			printf("[%lu ms] ",HAL_GetTick());
			}
			printf("%s",text);
		if (!std::isnan(value))
			{
			printf(": %.*f", decimals, value);
			}
			printf("\n");
		}
	}
*/



int main()
    {

	// El setup()

    // COSAS NO TOCAR INICIO
    HAL_Init(); // Init hal
    SystemClock_Config(); // Init reloj
    MX_GPIO_Init(); // Init gpio
    // COSAS NO TOCAR FINAL

    if (botonesIniciar() != STATUS_OK)
        {
        Error_Handler();
        }

    // (pend) paso 8: crea la tarea de la IMU. No toca el sensor todavia ni empieza a muestrear (eso es imuArrancar)
    if (imuIniciar() != STATUS_OK)
        {
        Error_Handler();
        }

    // (pend) paso 6 de la pantalla: crea las colas de frames y la tarea de la pantalla. La tarea inicia el SPI y la pantalla sola
    if (pantallaIniciar() != STATUS_OK)
        {
        Error_Handler();
        }

    usuarioIniciar();   // la tarea que llama a setup() y loop()

    vTaskStartScheduler();   // De momento sin tareas: solo corre la idle

    while (1)
        {
        }


    }
