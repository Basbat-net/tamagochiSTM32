/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_it.c
  * @brief   Interrupt Service Routines.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_it.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/
/* USER CODE BEGIN EV */
extern TIM_HandleTypeDef htim10;   // (pend) paso 4: el timer de muestreo de botones
extern TIM_HandleTypeDef htim11;   // El tim11 que está definidio fuera
extern TIM_HandleTypeDef htim9;    // (pend) paso 6: el timer de muestreo de la IMU (esta en imu.cpp)
extern I2C_HandleTypeDef hi2cImu;  // (pend) paso 5: el I2C de la IMU (esta en imu.cpp)
extern DMA_HandleTypeDef hdmaImuRx; // (pend) paso 5: el DMA que recibe sus datos
extern SPI_HandleTypeDef hspiPantalla;   // (pend) paso 5 de la pantalla: el SPI2 de la pantalla (esta en pantalla.cpp)
extern DMA_HandleTypeDef hdmaPantallaTx; // (pend) paso 5 de la pantalla: el DMA que le manda los pixeles
/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M4 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
   while (1)
  {
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
  * @brief This function handles Pre-fetch fault, memory access fault.
  */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}


void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}


// El handler para poder tirar del tim11 en vez del que usa RTOS
void TIM1_TRG_COM_TIM11_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim11);
}

// (pend) paso 4: este handler y todos los EXTI de abajo, hasta EXTI15_10
// Muestreo de los botones (TIM10, 1 kHz)
void TIM1_UP_TIM10_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim10);
}

// Interrupciones externas de los pines de los botones.
// HAL_GPIO_EXTI_IRQHandler limpia el flag del pin y llama a HAL_GPIO_EXTI_Callback
void EXTI0_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0);
}

void EXTI1_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_1);
}

void EXTI2_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_2);
}

void EXTI3_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3);
}

void EXTI4_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4);
}

// Los pines 5 a 9 comparten interrupcion: se pregunta por cada uno
void EXTI9_5_IRQHandler(void)
{
  for (uint16_t pin = GPIO_PIN_5; pin <= GPIO_PIN_9; pin <<= 1)
  {
    HAL_GPIO_EXTI_IRQHandler(pin);
  }
}

// Igual con los pines 10 a 15
void EXTI15_10_IRQHandler(void)
{
  for (uint16_t pin = GPIO_PIN_10; pin != 0; pin <<= 1)
  {
    HAL_GPIO_EXTI_IRQHandler(pin);
  }
}

// (pend) paso 6: muestreo de la IMU (TIM9, 50 Hz)
void TIM1_BRK_TIM9_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim9);
}

// (pend) paso 5: las tres interrupciones del I2C de la IMU. Solo pasan el aviso a HAL, que llama a los callbacks de callbacks_hal.cpp
void I2C3_EV_IRQHandler(void)
{
  HAL_I2C_EV_IRQHandler(&hi2cImu);
}

void I2C3_ER_IRQHandler(void)
{
  HAL_I2C_ER_IRQHandler(&hi2cImu);
}

void DMA1_Stream2_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdmaImuRx);
}

// (pend) paso 5 de la pantalla: el DMA que manda el frame (acaba y llama a HAL_SPI_TxCpltCallback)
void DMA1_Stream4_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdmaPantallaTx);
}

// (pend) paso 5 de la pantalla: los errores del SPI2 (llama a HAL_SPI_ErrorCallback)
void SPI2_IRQHandler(void)
{
  HAL_SPI_IRQHandler(&hspiPantalla);
}

/* USER CODE BEGIN 1 */
/* USER CODE END 1 */
