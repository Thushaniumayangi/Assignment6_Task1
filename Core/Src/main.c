/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "cmsis_os.h"
#include "usb_host.h"
#include <stdio.h>
#define LD4_Pin GPIO_PIN_12
#define LD4_GPIO_PORT GPIOD
#define LD3_Pin GPIO_PIN_13
#define LD3_GPIO_PORT GPIOD
#define LD5_Pin GPIO_PIN_14
#define LD5_GPIO_PORT GPIOD
#define LD6_Pin GPIO_PIN_15
#define LD6_GPIO_PORT GPIOD

/* Private variables ---------------------------------------------------------*/

/* Definitions for Task1 */
osThreadId_t Task1Handle;
const osThreadAttr_t Task1_attributes = {
  .name = "Task1",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for Task2 */
osThreadId_t Task2Handle;
const osThreadAttr_t Task2_attributes = {
  .name = "Task2",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for Task3 */
osThreadId_t Task3Handle;
const osThreadAttr_t Task3_attributes = {
  .name = "Task3",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for Semaphore1 */
osSemaphoreId_t Semaphore1Handle;
const osSemaphoreAttr_t Semaphore1_attributes = {
  .name = "Semaphore1"
};
/* Definitions for Semaphore2 */
osSemaphoreId_t Semaphore2Handle;
const osSemaphoreAttr_t Semaphore2_attributes = {
  .name = "Semaphore2"
};
/* Definitions for Semaphore3 */
osSemaphoreId_t Semaphore3Handle;
const osSemaphoreAttr_t Semaphore3_attributes = {
  .name = "Semaphore3"
};

/* Mutex Handle for printing */
osMutexId_t PrintMutexHandle;
const osMutexAttr_t PrintMutex_attributes = { .name = "PrintMutex" };

/* Global counter */
volatile int32_t globalCounter = 0;

/* Timer handle */
osTimerId_t SeqTimerHandle;
const osTimerAttr_t SeqTimer_attributes = { .name = "SeqTimer" };

/* Tracks which task/LED is active next */
static uint8_t next_task = 1;

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
void StartTask01(void *argument);
void StartTask02(void *argument);
void StartTask03(void *argument);
void SequentialTimerCallback(void *argument);


/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* Configure the system clock */
  SystemClock_Config();

  /* Initialize all configured peripherals */
  MX_GPIO_Init();

  /* Init scheduler */
  osKernelInitialize();

  /* Create mutex for printing */
  PrintMutexHandle = osMutexNew(&PrintMutex_attributes);

  /* Create the semaphore(s) - binary semaphores */
  Semaphore1Handle = osSemaphoreNew(1, 0, &Semaphore1_attributes);
  Semaphore2Handle = osSemaphoreNew(1, 0, &Semaphore2_attributes);
  Semaphore3Handle = osSemaphoreNew(1, 0, &Semaphore3_attributes);

  /* Create the thread(s) */
  Task1Handle = osThreadNew(StartTask01, NULL, &Task1_attributes);
  Task2Handle = osThreadNew(StartTask02, NULL, &Task2_attributes);
  Task3Handle = osThreadNew(StartTask03, NULL, &Task3_attributes);

  /* Create timer: 500 ms period */
  SeqTimerHandle = osTimerNew(SequentialTimerCallback, osTimerPeriodic, NULL, &SeqTimer_attributes);
  osTimerStart(SeqTimerHandle, 500);

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  { }
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pins : LD4_Pin LD3_Pin LD5_Pin LD6_Pin*/
  GPIO_InitStruct.Pin = LD4_Pin|LD3_Pin|LD5_Pin|LD6_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
}


/* ---------- Timer callback ---------- */
void SequentialTimerCallback(void *argument)
{
    switch (next_task) {
        case 1:
            osSemaphoreRelease(Semaphore1Handle);
            next_task = 2;
            break;
        case 2:
            osSemaphoreRelease(Semaphore2Handle);
            next_task = 3;
            break;
        case 3:
            osSemaphoreRelease(Semaphore3Handle);
            next_task = 1;
            break;
        default:
            next_task = 1;
            break;
    }
}

/* USER CODE BEGIN Header_StartTask01 */
/**
  * @brief  Function implementing the Task1 thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartTask01 */
void StartTask01(void *argument)
{
    for(;;)
    {
        /* Wait for semaphore signal from timer */
        osSemaphoreAcquire(Semaphore1Handle, osWaitForever);

        /* Increment global counter */
        globalCounter++;

        /* Blink LED (Green - LD4) */
        HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12);

        /* Print counter value with mutex */
        osMutexAcquire(PrintMutexHandle, osWaitForever);
        printf("T1 = %lu\r\n", (unsigned long)globalCounter);
        osMutexRelease(PrintMutexHandle);
    }
}

/* USER CODE BEGIN Header_StartTask02 */
/**
* @brief Function implementing the Task2 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask02 */
void StartTask02(void *argument)
{
	for(;;)
	{
		/* Wait for semaphore signal from timer */
		osSemaphoreAcquire(Semaphore2Handle, osWaitForever);

		globalCounter++;

		/* Blink LED (Orange - LD3) */
		HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_13);

		/* Print counter value with mutex */
		osMutexAcquire(PrintMutexHandle, osWaitForever);
		printf("T2 = %lu\r\n", (unsigned long)globalCounter);
		osMutexRelease(PrintMutexHandle);
	}
}

/* USER CODE BEGIN Header_StartTask03 */
/**
* @brief Function implementing the Task3 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask03 */
void StartTask03(void *argument)
{
	for(;;)
	{
		/* Wait for semaphore signal from timer */
		osSemaphoreAcquire(Semaphore3Handle, osWaitForever);

		globalCounter++;

		/* Blink LED (Red - LD5) */
		HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_14);

		/* Print counter value with mutex */
		osMutexAcquire(PrintMutexHandle, osWaitForever);
		printf("T3 = %lu\r\n", (unsigned long)globalCounter);
		osMutexRelease(PrintMutexHandle);
	}
}

/* Retarget */
int _write(int file, char *ptr, int len) {
	(void)file;
    for (int i = 0; i < len; i++) {
        ITM_SendChar(*ptr++);
    }
    return len;
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
