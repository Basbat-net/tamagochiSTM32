/**
 * @file priorities.h
 * @brief Single place for every interrupt priority and task priority.
 *
 * Plain C macros so it can be included from C and C++.
 *
 * INTERRUPT PRIORITIES (NVIC, group 4: 4 bits, all preemption)
 *   Lower number = more urgent.
 *   An ISR that calls any FreeRTOS "...FromISR" function MUST have a number
 *   >= IRQ_PRIO_SYSCALL_MAX. More urgent ISRs (number < IRQ_PRIO_SYSCALL_MAX)
 *   are never masked by the kernel and must not touch the kernel at all.
 *
 * TASK PRIORITIES (FreeRTOS, configMAX_PRIORITIES = 8)
 *   Higher number = more urgent. Idle = 0. The app task is the lowest on
 *   purpose, so a non-blocking loop written by a teammate cannot starve any
 *   driver task.
 *
 * Values below are a DRAFT from plan.md, to be revised when each module is
 * written.
 */
#ifndef FOUNDATION_PRIORITIES_H
#define FOUNDATION_PRIORITIES_H

/* ---- Interrupt priorities ------------------------------------------------ */
#define IRQ_PRIO_TICK           0   /* HAL timebase (TIM11). Only calls HAL_IncTick, never FreeRTOS */
#define IRQ_PRIO_SYSCALL_MAX    5   /* == configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY */

#define IRQ_PRIO_COMMS          5   /* USART2 + its DMA streams, LINK EXTI */
#define IRQ_PRIO_IMU            6   /* IMU sampling timer, I2C DMA */
#define IRQ_PRIO_BUTTONS        7   /* button sampling timer, button EXTI */
#define IRQ_PRIO_SCREEN         8   /* SPI2 DMA complete */

#define IRQ_PRIO_KERNEL         15  /* PendSV and SysTick: lowest, owned by FreeRTOS */

/* ---- Task priorities ----------------------------------------------------- */
#define TASK_PRIO_IDLE          0   /* FreeRTOS idle task */
#define TASK_PRIO_APP           1   /* teammates' code */
#define TASK_PRIO_SCREEN        2
#define TASK_PRIO_COMMS_TX      3
#define TASK_PRIO_BUTTONS       4
#define TASK_PRIO_IMU           5
#define TASK_PRIO_COMMS_RX      6   /* DMA ring buffer must be drained in time */
/* 7 is free. The FreeRTOS timer service task runs at 2 (configTIMER_TASK_PRIORITY). */

#endif /* FOUNDATION_PRIORITIES_H */
