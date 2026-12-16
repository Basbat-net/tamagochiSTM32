#include "FreeRTOS.h"
#include "task.h"
#include "main.h"


static StaticTask_t idleTaskTCB;
static StackType_t  idleTaskStack[configMINIMAL_STACK_SIZE];

// Donde ubico en memoria una idle task ( las que son de prio caca y se les puede pisar)
void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t **ppxIdleTaskStackBuffer,
                                   uint32_t *pulIdleTaskStackSize)
{
  *ppxIdleTaskTCBBuffer   = &idleTaskTCB;
  *ppxIdleTaskStackBuffer = idleTaskStack;
  *pulIdleTaskStackSize   = configMINIMAL_STACK_SIZE;
}

static StaticTask_t timerTaskTCB;
static StackType_t  timerTaskStack[configTIMER_TASK_STACK_DEPTH];

// Donde ubico una timer task
void vApplicationGetTimerTaskMemory(StaticTask_t **ppxTimerTaskTCBBuffer,
                                    StackType_t **ppxTimerTaskStackBuffer,
                                    uint32_t *pulTimerTaskStackSize)
{
  *ppxTimerTaskTCBBuffer   = &timerTaskTCB;
  *ppxTimerTaskStackBuffer = timerTaskStack;
  *pulTimerTaskStackSize   = configTIMER_TASK_STACK_DEPTH;
}

// ERRORES PARA CUANDO FALLAN COSAS DE MEMORIA

// Error por si se pasa de su alocación en el stack
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
  (void)xTask;
  (void)pcTaskName;
  Error_Handler();
}

// Error para si el heap peta por estar llena
void vApplicationMallocFailedHook(void)
{
  Error_Handler();
}
