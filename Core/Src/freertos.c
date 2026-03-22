#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* USER CODE BEGIN Includes */
#include <stdio.h>
/* USER CODE END Includes */

/* USER CODE BEGIN Variables */
extern TIM_HandleTypeDef htim1;
extern ADC_HandleTypeDef hadc1;

volatile uint32_t g_adcRaw    = 0;
volatile uint32_t g_pulseWidth = 150;
/* USER CODE END Variables */

/* USER CODE BEGIN FunctionPrototypes */
void StartServoTask(void const * argument);
void StartPrintTask(void const * argument);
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

/*
 * HOW THE MATH WORKS:
 *
 * ADC reads 0 to 4095 (12-bit)
 * Servo needs pulse width 100 to 200 ticks
 *   100 ticks = 1.0ms = 0 degrees
 *   150 ticks = 1.5ms = 90 degrees
 *   200 ticks = 2.0ms = 180 degrees
 *
 * Formula to map ADC to pulse:
 *   pulse = 100 + (adcRaw * 100) / 4095
 *
 * Example:
 *   adcRaw = 0    -> pulse = 100  -> 0 degrees
 *   adcRaw = 2047 -> pulse = 150  -> 90 degrees
 *   adcRaw = 4095 -> pulse = 200  -> 180 degrees
 */

void StartServoTask(void const * argument)
{
    printf("[SERVO] Task started\r\n");
    printf("[SERVO] Turn potentiometer on PA0 to move servo\r\n");

    for (;;)
    {
        // Step 1: Read potentiometer on PA0
        HAL_ADC_Start(&hadc1);

        if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
        {
            // Step 2: Get 12-bit raw value (0 to 4095)
            g_adcRaw = HAL_ADC_GetValue(&hadc1);

            // Step 3: Map ADC value to servo pulse width
            // pulse range = 100 to 200 ticks (100 tick range)
            g_pulseWidth = 100 + (g_adcRaw * 100) / 4095;

            // Step 4: Send pulse width to timer
            __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, g_pulseWidth);
        }
        else
        {
            printf("[SERVO] ADC timeout error\r\n");
        }

        // Run every 20ms — matches servo refresh rate
        osDelay(20);
    }
}

void StartPrintTask(void const * argument)
{
    printf("[PRINT] Task started — printing every 500ms\r\n");

    for (;;)
    {
        uint32_t degrees = ((g_pulseWidth - 100) * 180) / 100;

        printf("[PRINT] Pot: %4lu | Pulse: %3lu ticks | Angle: %3lu deg\r\n",
               g_adcRaw, g_pulseWidth, degrees);

        osDelay(500);
    }
}

/* USER CODE END Application */
