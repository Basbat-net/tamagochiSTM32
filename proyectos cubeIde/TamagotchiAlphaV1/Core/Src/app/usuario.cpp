// La parte de RTOS de usuario.hpp
#include "usuario.hpp"

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "rtos/prioridades.h"

// Si ningun fichero define setup() o loop(), se usan estas (vacias)
__attribute__((weak)) void setup()
    {
    }

__attribute__((weak)) void loop()
    {
    esperar(1000);
    }

void esperar(uint32_t ms)
    {
    vTaskDelay(pdMS_TO_TICKS(ms));
    }

static void tareaUsuario(void *)
    {
    setup();
    for (;;)
        {
        loop();
        }
    }

void usuarioIniciar()
    {
    if (xTaskCreate(tareaUsuario, "usuario", 1024, nullptr, TASK_PRIO_APP, nullptr) != pdPASS)
        {
        Error_Handler();
        }
    }
