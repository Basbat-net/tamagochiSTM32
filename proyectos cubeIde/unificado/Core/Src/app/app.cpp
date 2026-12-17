// Arranque del programa: aqui solo se inician el reloj y los sistemas.
// El codigo propio NO va aqui: va en setup() y loop(), en Core/Src/app/juego.cpp
#include "main.h"
#include "gpio.h"
#include "FreeRTOS.h"
#include "task.h"
#include "usuario.hpp"
#include "botones.hpp"
#include "haptica.hpp"
#include "imu.hpp"
#include "ldr.hpp"
#include "pantalla.hpp"

// NO TOCAR INICIO
// Hace falta para que el print funcione
extern "C" int __io_putchar(int ch)
    {
    ITM_SendChar(ch);
    return ch;
    }
// NO TOCAR FINAL

// Configs de los relojes 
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

int main()
    {
    // COSAS NO TOCAR INICIO
    HAL_Init(); // Init hal
    SystemClock_Config(); // Init reloj
    MX_GPIO_Init(); // Init gpio
    // COSAS NO TOCAR FINAL

    // Vibracion (antes que los botones, que la usan)
    if (hapticaIniciar() != STATUS_OK)
        {
        Error_Handler();
        }

    // Botones
    if (botonesIniciar() != STATUS_OK)
        {
        Error_Handler();
        }

    // IMU: solo se prepara, no mide hasta que se llama a imuArrancar()
    if (imuIniciar() != STATUS_OK)
        {
        Error_Handler();
        }

    // Sensor de luz LDR (PA1 / ADC1_IN1) para ciclo dia/noche
    if (ldrIniciar() != STATUS_OK)
        {
        Error_Handler();
        }

    // Pantalla
    if (pantallaIniciar() != STATUS_OK)
        {
        Error_Handler();
        }

    usuarioIniciar();   // la tarea que llama a setup() y loop()

    vTaskStartScheduler();

    while (1)
        {
    	// el codigo va aquí
        }
    }
