#include "haptica.hpp"
#include "main.h"
#include "FreeRTOS.h"
#include "timers.h"

static GPIO_TypeDef *const PUERTO_MOTOR = GPIOE;
static constexpr uint16_t PIN_MOTOR = GPIO_PIN_9;

// Temporizador software de un solo disparo: el que apaga el motor
static StaticTimer_t estructuraTemporizador;
static TimerHandle_t temporizador = nullptr;

static void motor(bool encendido)
    {
    HAL_GPIO_WritePin(PUERTO_MOTOR, PIN_MOTOR, encendido ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }

static void finDeVibracion(TimerHandle_t)
    {
    motor(false);
    }

status_t hapticaIniciar()
    {
    if (temporizador != nullptr)
        {
        return STATUS_BUSY;
        }

    __HAL_RCC_GPIOE_CLK_ENABLE();
    motor(false);                       // apagado antes de que el pin sea salida
    GPIO_InitTypeDef pin = {};
    pin.Pin = PIN_MOTOR;
    pin.Mode = GPIO_MODE_OUTPUT_PP;
    pin.Pull = GPIO_NOPULL;
    pin.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(PUERTO_MOTOR, &pin);

    temporizador = xTimerCreateStatic("haptica", pdMS_TO_TICKS(DURACION_VIBRACION_MS), pdFALSE,
                                      nullptr, finDeVibracion, &estructuraTemporizador);
    return (temporizador != nullptr) ? STATUS_OK : STATUS_ERROR;
    }

status_t vibrar(uint32_t duracionMs)
    {
    if (temporizador == nullptr)
        {
        return STATUS_NOT_READY;
        }
    if (pdMS_TO_TICKS(duracionMs) == 0)
        {
        return STATUS_INVALID_ARG;
        }

    motor(true);
    // Cambiar el periodo tambien arranca (o reinicia) el temporizador
    if (xTimerChangePeriod(temporizador, pdMS_TO_TICKS(duracionMs), 0) != pdPASS)
        {
        motor(false);                   // sin temporizador no habria quien lo apagase
        return STATUS_FULL;
        }
    return STATUS_OK;
    }
