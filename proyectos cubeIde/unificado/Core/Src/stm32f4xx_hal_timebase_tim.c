#include "stm32f4xx_hal.h"

TIM_HandleTypeDef htim11; // el handle del timer

/**
  * @brief  Configure TIM11 as the 1 ms HAL time base.
  * @note   Called by HAL_Init() and again by HAL_RCC_ClockConfig() once the
  *         clock tree is final, so the prescaler is recomputed after the PLL.
  */

// PARTE DE CARGARSE HALL

// En la stm32 tenemos que usar SysTick para RTOS, y tanto Hal como freeRtos lo quieren, asi que si quiero
// poner para que freeRTOS lo use necesito mover el que usa la funcion HAL, que en este
// caso va a ser TIM11. Esta funcion no es más que todas las inicializaciones para que
// use ese timer y hal me deje el SysTick tranquilo

HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority)
{

  // Variables para las configs del reloj como tal
  RCC_ClkInitTypeDef clkconfig;
  uint32_t uwTimclock;
  uint32_t uwPrescalerValue;
  uint32_t pFLatency;
  HAL_StatusTypeDef status;

  __HAL_RCC_TIM11_CLK_ENABLE(); // La linea que activa como tal el reloj

  // Esto es lo que luego mete los datos dentro de clkconfig
  HAL_RCC_GetClockConfig(&clkconfig, &pFLatency);

  // Un pequeño ifElse para decidir el timer del reloj, en nuestro caso el else
  // nunca se ejecuta pero este codigo está pensado para poder cambiarse asi que me
  // curo en salud
  if (clkconfig.APB2CLKDivider == RCC_HCLK_DIV1)
  {
    uwTimclock = HAL_RCC_GetPCLK2Freq();
  }
  else
  {
    uwTimclock = 2U * HAL_RCC_GetPCLK2Freq();
  }


  // Ponemos el prescaler para que nos salga una frecuencia de 1Mhz (basta)
  uwPrescalerValue = (uint32_t)((uwTimclock / 1000000U) - 1U);

  // Todas las cosas que definen el timer
  htim11.Instance = TIM11; // donde
  htim11.Init.Period = (1000000U / 1000U) - 1U; // hasta donde llega el overflow (999 en este caso)        /* 1 kHz update */
  htim11.Init.Prescaler = uwPrescalerValue; // El prescaler de arriba
  // Estos 3 dan un poco igual
  htim11.Init.ClockDivision = 0U;
  htim11.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim11.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;


  // aplicamos los ajustes al timer
  status = HAL_TIM_Base_Init(&htim11);
  if (status == HAL_OK)
  {
	// Ha pasado los registros
    status = HAL_TIM_Base_Start_IT(&htim11);
    if (status == HAL_OK)
    {
      // Ha pasado los interrupts
      HAL_NVIC_EnableIRQ(TIM1_TRG_COM_TIM11_IRQn);

      // mini check para que la prioridad no me suba de 15 y reviente
      if (TickPriority < (1UL << __NVIC_PRIO_BITS))
      {
        HAL_NVIC_SetPriority(TIM1_TRG_COM_TIM11_IRQn, TickPriority, 0U);
        uwTickPrio = TickPriority;
      }
      else
      {
        status = HAL_ERROR;
      }
    }
  }

  return status;
}


// Estas dos son solo para que me llamen a tim11 y no al sysTick
void HAL_SuspendTick(void)
{
  __HAL_TIM_DISABLE_IT(&htim11, TIM_IT_UPDATE);
}

void HAL_ResumeTick(void)
{
  __HAL_TIM_ENABLE_IT(&htim11, TIM_IT_UPDATE);
}
