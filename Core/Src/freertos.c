/* USER CODE BEGIN Header */
/**
 * @brief   : Module 7E1 - Binary Semaphore Button to Task
 * @course  : STM32 Professional - Altrobyte Automation
 * @author  : Pawan Meena
 * @company : Altrobyte Automation Pvt Ltd
 */
/* USER CODE END Header */

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "main.h"
#include "cmsis_os.h"

/* USER CODE BEGIN Includes */
#include <stdio.h>
/* USER CODE END Includes */

/* USER CODE BEGIN Variables */
SemaphoreHandle_t btnSemaphore = NULL;
/* USER CODE END Variables */

/* USER CODE BEGIN FunctionPrototypes */
void StartButtonTask(void const * argument);
/* USER CODE END FunctionPrototypes */

void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t  **ppxIdleTaskStackBuffer,
                                   uint32_t      *pulIdleTaskStackSize)
{
    static StaticTask_t xIdleTaskTCBBuffer;
    static StackType_t  xIdleStack[configMINIMAL_STACK_SIZE];
    *ppxIdleTaskTCBBuffer   = &xIdleTaskTCBBuffer;
    *ppxIdleTaskStackBuffer = &xIdleStack[0];
    *pulIdleTaskStackSize   = configMINIMAL_STACK_SIZE;
}

/* USER CODE BEGIN Application */

/* ================================================================
 * EXTI CALLBACK - called by HAL when PC13 button is pressed
 * Runs inside ISR - KEEP IT SHORT
 * Only give semaphore here - no printf, no heavy work
 * ================================================================ */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin != B1_Pin) return;

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    /* Give semaphore from ISR
     * This wakes ButtonTask if it was sleeping        */
    xSemaphoreGiveFromISR(btnSemaphore, &xHigherPriorityTaskWoken);

    /* If ButtonTask has higher priority than current task,
     * yield immediately so it runs right after ISR exit */
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/* ================================================================
 * BUTTON TASK
 * Creates semaphore then sleeps on xSemaphoreTake()
 * Wakes ONLY when button is pressed - zero CPU waste
 * ================================================================ */
void StartButtonTask(void const * argument)
{
    /* Create binary semaphore
     * Starts EMPTY - task will block immediately on Take()
     * ISR will Give() it when button is pressed         */
    btnSemaphore = xSemaphoreCreateBinary();
    if (btnSemaphore == NULL)
    {
        printf("[BTN_TASK] ERROR: Semaphore creation failed!\r\n");
        vTaskDelete(NULL);
        return;
    }

    uint32_t pressCount = 0;
    printf("[BTN_TASK] Ready. Press Blue Button (PC13)...\r\n");

    for (;;)
    {
        /* Sleep here until ISR gives semaphore
         * portMAX_DELAY = wait forever
         * Task uses ZERO CPU while sleeping           */
        if (xSemaphoreTake(btnSemaphore, portMAX_DELAY) == pdTRUE)
        {
            pressCount++;

            /* Toggle LED */
            HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);

            uint8_t ledState = HAL_GPIO_ReadPin(LD2_GPIO_Port, LD2_Pin);

            printf("[BTN_TASK] Button pressed! Count: %lu | LED: %s\r\n",
                   pressCount,
                   ledState ? "ON" : "OFF");

            /* Software debounce
             * vTaskDelay keeps CPU free during debounce
             * Ignores button bounces for 200ms          */
            vTaskDelay(pdMS_TO_TICKS(200));
        }
    }
}

/* USER CODE END Application */
