/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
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
#include "cmsis_os.h"
#include "fatfs.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "st7789.h"
#include "queue.h"
#include "ds18b20.h"
#include "bmp280.h"
#include "ui_color.h"
#include "semphr.h"
#include <stdio.h>
#include <string.h>
#include "lora_uart.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum {
	BTN_NONE = 0, BTN_1, BTN_2, BTN_3
} ScreenMode_t;

typedef struct {
	ScreenMode_t screen;	// Какой экран рисовать (BTN_1, BTN_2, BTN_3)
	uint8_t is_ok;			// Статус датчика (1 = ОК, 0 = ошибка)
	float val1;				// Вольтаж или Температура
	float val2;				// Давление (мм рт. ст.)
	uint16_t raw;			// Сырое значение АЦП
} SensorMsg_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;
DMA_HandleTypeDef hdma_spi1_tx;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart1;

osThreadId Task_SensorsHandle;
osThreadId Task_ButtonsHandle;
osThreadId Task_UIHandle;
osMessageQId SensorQueueHandle;
/* USER CODE BEGIN PV */
QueueHandle_t xSensorQueue;
QueueHandle_t xLoRaQueue;
volatile uint16_t g_last_exti_pin = 0;
volatile ScreenMode_t g_active_screen = BTN_NONE;

SemaphoreHandle_t xBtnSemaphore;
SemaphoreHandle_t xI2CMutex;
SemaphoreHandle_t xSpiMutex;
QueueHandle_t xSdQueue;
volatile uint8_t g_sd_ok = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
static void MX_SPI1_Init(void);
static void MX_TIM2_Init(void);
static void MX_USART1_UART_Init(void);
void StartTaskSensors(void const *argument);
void StartTaskButtons(void const *argument);
void StartTaskUI(void const *argument);

/* USER CODE BEGIN PFP */
void StartTaskSD(void const *argument);
void StartTaskLoRa(void const *argument);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {

	/* USER CODE BEGIN 1 */

	/* USER CODE END 1 */

	/* MCU Configuration--------------------------------------------------------*/

	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();

	/* USER CODE BEGIN Init */

	/* USER CODE END Init */

	/* Configure the system clock */
	SystemClock_Config();

	/* USER CODE BEGIN SysInit */

	/* USER CODE END SysInit */

	/* Initialize all configured peripherals */
	MX_GPIO_Init();
	MX_DMA_Init();
	MX_ADC1_Init();
	MX_I2C1_Init();
	MX_SPI1_Init();
	MX_TIM2_Init();
	MX_FATFS_Init();
	MX_USART1_UART_Init();
	/* USER CODE BEGIN 2 */
	HAL_ADCEx_Calibration_Start(&hadc1);
	HAL_TIM_Base_Start(&htim2);
	BMP280_Init();
	UIColor_Init();

	xSensorQueue = xQueueCreate(4, sizeof(SensorMsg_t));
	xBtnSemaphore = xSemaphoreCreateBinary();
	xSpiMutex = xSemaphoreCreateMutex();
	xSdQueue = xQueueCreate(4, sizeof(SensorMsg_t));

	LoRaUART_Init();
	xLoRaQueue = xQueueCreate(4, sizeof(SensorMsg_t));
	/* USER CODE END 2 */

	/* USER CODE BEGIN RTOS_MUTEX */
	/* add mutexes, ... */
	/* USER CODE END RTOS_MUTEX */

	/* USER CODE BEGIN RTOS_SEMAPHORES */
	/* add semaphores, ... */
	/* USER CODE END RTOS_SEMAPHORES */

	/* USER CODE BEGIN RTOS_TIMERS */
	/* start timers, add new ones, ... */
	/* USER CODE END RTOS_TIMERS */

	/* Create the queue(s) */
	/* USER CODE BEGIN RTOS_QUEUES */
	/* add queues, ... */
	/* USER CODE END RTOS_QUEUES */

	/* Create the thread(s) */
	/* definition and creation of Task_Sensors */
	osThreadDef(Task_Sensors, StartTaskSensors, osPriorityNormal, 0, 256);
	Task_SensorsHandle = osThreadCreate(osThread(Task_Sensors), NULL);

	/* definition and creation of Task_Buttons */
	osThreadDef(Task_Buttons, StartTaskButtons, osPriorityAboveNormal, 0, 128);
	Task_ButtonsHandle = osThreadCreate(osThread(Task_Buttons), NULL);

	/* definition and creation of Task_UI */
	osThreadDef(Task_UI, StartTaskUI, osPriorityBelowNormal, 0, 256);
	Task_UIHandle = osThreadCreate(osThread(Task_UI), NULL);

	/* USER CODE BEGIN RTOS_THREADS */
	osThreadDef(Task_SD, StartTaskSD, osPriorityLow, 0, 384);
	osThreadCreate(osThread(Task_SD), NULL);

	osThreadDef(Task_LoRa, StartTaskLoRa, osPriorityLow, 0, 256);
	osThreadCreate(osThread(Task_LoRa), NULL);
	/* USER CODE END RTOS_THREADS */

	/* Start scheduler */
	osKernelStart();

	/* We should never get here as control is now taken by the scheduler */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1) {
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */
	}
	/* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
	RCC_OscInitTypeDef RCC_OscInitStruct = { 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct = { 0 };
	RCC_PeriphCLKInitTypeDef PeriphClkInit = { 0 };

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
	RCC_OscInitStruct.HSEState = RCC_HSE_ON;
	RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
	RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
		Error_Handler();
	}
	PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
	PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
	if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) {
		Error_Handler();
	}
}

/**
 * @brief ADC1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_ADC1_Init(void) {

	/* USER CODE BEGIN ADC1_Init 0 */

	/* USER CODE END ADC1_Init 0 */

	ADC_ChannelConfTypeDef sConfig = { 0 };

	/* USER CODE BEGIN ADC1_Init 1 */

	/* USER CODE END ADC1_Init 1 */

	/** Common config
	 */
	hadc1.Instance = ADC1;
	hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
	hadc1.Init.ContinuousConvMode = DISABLE;
	hadc1.Init.DiscontinuousConvMode = DISABLE;
	hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
	hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
	hadc1.Init.NbrOfConversion = 1;
	if (HAL_ADC_Init(&hadc1) != HAL_OK) {
		Error_Handler();
	}

	/** Configure Regular Channel
	 */
	sConfig.Channel = ADC_CHANNEL_0;
	sConfig.Rank = ADC_REGULAR_RANK_1;
	sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
	if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK) {
		Error_Handler();
	}
	/* USER CODE BEGIN ADC1_Init 2 */

	/* USER CODE END ADC1_Init 2 */

}

/**
 * @brief I2C1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_I2C1_Init(void) {

	/* USER CODE BEGIN I2C1_Init 0 */

	/* USER CODE END I2C1_Init 0 */

	/* USER CODE BEGIN I2C1_Init 1 */

	/* USER CODE END I2C1_Init 1 */
	hi2c1.Instance = I2C1;
	hi2c1.Init.ClockSpeed = 100000;
	hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
	hi2c1.Init.OwnAddress1 = 0;
	hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
	hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
	hi2c1.Init.OwnAddress2 = 0;
	hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
	hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
	if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
		Error_Handler();
	}
	/* USER CODE BEGIN I2C1_Init 2 */

	/* USER CODE END I2C1_Init 2 */

}

/**
 * @brief SPI1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_SPI1_Init(void) {

	/* USER CODE BEGIN SPI1_Init 0 */

	/* USER CODE END SPI1_Init 0 */

	/* USER CODE BEGIN SPI1_Init 1 */

	/* USER CODE END SPI1_Init 1 */
	/* SPI1 parameter configuration*/
	hspi1.Instance = SPI1;
	hspi1.Init.Mode = SPI_MODE_MASTER;
	hspi1.Init.Direction = SPI_DIRECTION_2LINES;
	hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
	hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
	hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
	hspi1.Init.NSS = SPI_NSS_SOFT;
	hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;
	hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
	hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
	hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
	hspi1.Init.CRCPolynomial = 10;
	if (HAL_SPI_Init(&hspi1) != HAL_OK) {
		Error_Handler();
	}
	/* USER CODE BEGIN SPI1_Init 2 */

	/* USER CODE END SPI1_Init 2 */

}

/**
 * @brief TIM2 Initialization Function
 * @param None
 * @retval None
 */
static void MX_TIM2_Init(void) {

	/* USER CODE BEGIN TIM2_Init 0 */

	/* USER CODE END TIM2_Init 0 */

	TIM_ClockConfigTypeDef sClockSourceConfig = { 0 };
	TIM_MasterConfigTypeDef sMasterConfig = { 0 };

	/* USER CODE BEGIN TIM2_Init 1 */

	/* USER CODE END TIM2_Init 1 */
	htim2.Instance = TIM2;
	htim2.Init.Prescaler = 71;
	htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
	htim2.Init.Period = 65535;
	htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
	if (HAL_TIM_Base_Init(&htim2) != HAL_OK) {
		Error_Handler();
	}
	sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
	if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK) {
		Error_Handler();
	}
	sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
	sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
	if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig)
			!= HAL_OK) {
		Error_Handler();
	}
	/* USER CODE BEGIN TIM2_Init 2 */

	/* USER CODE END TIM2_Init 2 */

}

/**
 * @brief USART1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART1_UART_Init(void) {

	/* USER CODE BEGIN USART1_Init 0 */

	/* USER CODE END USART1_Init 0 */

	/* USER CODE BEGIN USART1_Init 1 */

	/* USER CODE END USART1_Init 1 */
	huart1.Instance = USART1;
	huart1.Init.BaudRate = 115200;
	huart1.Init.WordLength = UART_WORDLENGTH_8B;
	huart1.Init.StopBits = UART_STOPBITS_1;
	huart1.Init.Parity = UART_PARITY_NONE;
	huart1.Init.Mode = UART_MODE_TX_RX;
	huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart1.Init.OverSampling = UART_OVERSAMPLING_16;
	if (HAL_UART_Init(&huart1) != HAL_OK) {
		Error_Handler();
	}
	/* USER CODE BEGIN USART1_Init 2 */

	/* USER CODE END USART1_Init 2 */

}

/**
 * Enable DMA controller clock
 */
static void MX_DMA_Init(void) {

	/* DMA controller clock enable */
	__HAL_RCC_DMA1_CLK_ENABLE();

	/* DMA interrupt init */
	/* DMA1_Channel3_IRQn interrupt configuration */
	HAL_NVIC_SetPriority(DMA1_Channel3_IRQn, 5, 0);
	HAL_NVIC_EnableIRQ(DMA1_Channel3_IRQn);

}

/**
 * @brief GPIO Initialization Function
 * @param None
 * @retval None
 */
static void MX_GPIO_Init(void) {
	GPIO_InitTypeDef GPIO_InitStruct = { 0 };
	/* USER CODE BEGIN MX_GPIO_Init_1 */
	__HAL_RCC_AFIO_CLK_ENABLE();
	/* USER CODE END MX_GPIO_Init_1 */

	/* GPIO Ports Clock Enable */
	__HAL_RCC_GPIOD_CLK_ENABLE();
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();

	/*Configure GPIO pin Output Level */
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1 | GPIO_PIN_4, GPIO_PIN_SET);

	/*Configure GPIO pin Output Level */
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_10,
			GPIO_PIN_SET);

	/*Configure GPIO pin : PA1 */
	GPIO_InitStruct.Pin = GPIO_PIN_1;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	/*Configure GPIO pin : PA4 */
	GPIO_InitStruct.Pin = GPIO_PIN_4;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	/*Configure GPIO pins : PB0 PB1 PB10 */
	GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_10;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	/*Configure GPIO pins : PB12 PB13 PB14 */
	GPIO_InitStruct.Pin = GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14;
	GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	/* EXTI interrupt init*/
	HAL_NVIC_SetPriority(EXTI15_10_IRQn, 5, 0);
	HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

	/* USER CODE BEGIN MX_GPIO_Init_2 */

	/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) {
	if (huart->Instance == USART1) {
		LoRaUART_Init();
	}
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
	if (huart->Instance == USART1) {
		LoRaUART_RxCallback();
	}
}

void StartTaskLoRa(void const *argument) {
	SensorMsg_t tx_msg;
	uint8_t remote_ch = 0;

	for (;;) {
		/* 1. Проверяем, не прилетела ли по радиоканалу команда сменить канал */
		if (LoRaUART_ReadCommand(&remote_ch)) {
			if (remote_ch == 1)
				g_active_screen = BTN_1;
			if (remote_ch == 2)
				g_active_screen = BTN_2;
			if (remote_ch == 3)
				g_active_screen = BTN_3;
		}

		/* 2. Если есть свежие данные с датчиков — отправляем в Heltec по UART */
		if (xQueueReceive(xLoRaQueue, &tx_msg, pdMS_TO_TICKS(100)) == pdPASS) {
			LoRaUART_SendTelemetry((uint8_t) tx_msg.screen, tx_msg.val1,
					tx_msg.val2, tx_msg.raw);
		}
	}
}

void StartTaskSD(void const *argument) {
	SensorMsg_t sd_msg;
	static FIL log_file;
	uint8_t file_opened = 0;
	char line_buf[64];
	UINT bw;

	/* Монтируем SD-карту уже после запуска FreeRTOS! */
	if (xSemaphoreTake(xSpiMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
		if (f_mount(&USERFatFS, USERPath, 1) == FR_OK) {
			g_sd_ok = 1;
			if (f_open(&log_file, "log.csv", FA_OPEN_ALWAYS | FA_WRITE)
					== FR_OK) {
				f_lseek(&log_file, f_size(&log_file));
				if (f_size(&log_file) == 0) {
					const char *hdr = "Time_ms;Channel;Val1;Val2;Raw\n";
					f_write(&log_file, hdr, strlen(hdr), &bw);
				}
				f_sync(&log_file);
				file_opened = 1;
			}
			ST7789_DrawString(20, 125, "SD FAT32 READY! ", COLOR_GREEN,
			COLOR_BLACK, 2);
		} else {
			g_sd_ok = 0;
			ST7789_DrawString(20, 125, "SD MOUNT ERR!   ", COLOR_RED,
			COLOR_BLACK, 2);
		}
		xSemaphoreGive(xSpiMutex);
	}

	for (;;) {
		if (xQueueReceive(xSdQueue, &sd_msg, portMAX_DELAY) == pdPASS) {
			if (file_opened
					&& xSemaphoreTake(xSpiMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
				int len = snprintf(line_buf, sizeof(line_buf),
						"%lu;CH%d;%.2f;%.2f;%u\n", HAL_GetTick(),
						(int) sd_msg.screen, sd_msg.val1, sd_msg.val2,
						sd_msg.raw);
				if (len > 0) {
					f_write(&log_file, line_buf, (UINT) len, &bw);
					f_sync(&log_file);
				}
				xSemaphoreGive(xSpiMutex);
			}
		}
	}
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
	if (GPIO_Pin == GPIO_PIN_12 || GPIO_Pin == GPIO_PIN_13 || GPIO_Pin ==
	GPIO_PIN_14) {
		g_last_exti_pin = GPIO_Pin;
		BaseType_t xHigherPriorityTaskWoken = pdFALSE;
		xSemaphoreGiveFromISR(xBtnSemaphore, &xHigherPriorityTaskWoken);
		portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	}
}
/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartTaskSensors */
/**
 * @brief  Function implementing the Task_Sensors thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartTaskSensors */
void StartTaskSensors(void const *argument) {
	/* USER CODE BEGIN 5 */
	/* Infinite loop */
	SensorMsg_t msg;

	for (;;) {
		ScreenMode_t current = g_active_screen;

		if (current == BTN_1) {
			HAL_ADC_Start(&hadc1);
			HAL_ADC_PollForConversion(&hadc1, 10);
			uint32_t raw = HAL_ADC_GetValue(&hadc1);

			msg.screen = BTN_1;
			msg.is_ok = 1;
			msg.val1 = (raw * 3.3f) / 4095.0f;
			msg.val2 = 0.0f;
			msg.raw = (uint16_t) raw;

			xQueueSend(xSensorQueue, &msg, 0);
			xQueueSend(xLoRaQueue, &msg, 0);

			if (g_sd_ok) {
				xQueueSend(xSdQueue, &msg, 0);
			}
			osDelay(200);
		} else if (current == BTN_2) {
			float temp = 0.0f, press = 0.0f;
			msg.screen = BTN_2;
			if (BMP280_ReadData(&temp, &press)) {
				msg.is_ok = 1;
				msg.val1 = temp;
				msg.val2 = press;
			} else {
				msg.is_ok = 0;
			}

			xQueueSend(xSensorQueue, &msg, 0);
			xQueueSend(xLoRaQueue, &msg, 0);

			if (g_sd_ok) {
				xQueueSend(xSdQueue, &msg, 0);
			}
			osDelay(500);
		} else if (current == BTN_3) {
			msg.screen = BTN_3;
			if (DS18B20_StartConversion()) {
				osDelay(750); //Усыпляем только эту задачу! Кнопки работают мгновенно
				float temp = DS18B20_ReadResult();
				if (temp < -100.0f) {
					msg.is_ok = 0;
				} else {
					msg.is_ok = 1;
					msg.val1 = temp;
				}
			} else {
				msg.is_ok = 0;
			}

			xQueueSend(xSensorQueue, &msg, 0);
			xQueueSend(xLoRaQueue, &msg, 0);

			if (g_sd_ok) {
				xQueueSend(xSdQueue, &msg, 0);
			}
			osDelay(250);
		} else {
			osDelay(50);
		}
	}
	/* USER CODE END 5 */
}

/* USER CODE BEGIN Header_StartTaskButtons */
/**
 * @brief Function implementing the Task_Buttons thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartTaskButtons */
void StartTaskButtons(void const *argument) {
	/* USER CODE BEGIN StartTaskButtons */
	/* Infinite loop */
	for (;;) {
		if (xSemaphoreTake(xBtnSemaphore, portMAX_DELAY) == pdTRUE) {
			osDelay(40); // Антидребезг 40 мс без блокировки других задач

			if (g_last_exti_pin == GPIO_PIN_12) {
				g_active_screen = BTN_1;
			} else if (g_last_exti_pin == GPIO_PIN_13) {
				g_active_screen = BTN_2;
			} else if (g_last_exti_pin == GPIO_PIN_14) {
				g_active_screen = BTN_3;
			}

			/* Сбрасываем повторные срабатывания семафора, возникшие за время дребезга */
			xSemaphoreTake(xBtnSemaphore, 0);
		}
	}
	/* USER CODE END StartTaskButtons */
}

/* USER CODE BEGIN Header_StartTaskUI */
/**
 * @brief Function implementing the Task_UI thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartTaskUI */
void StartTaskUI(void const *argument) {
	/* USER CODE BEGIN StartTaskUI */
	/* Infinite loop */
	SensorMsg_t rx_msg;

	for (;;) {
		if (xQueueReceive(xSensorQueue, &rx_msg, portMAX_DELAY) == pdPASS) {
			if (xSemaphoreTake(xSpiMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
				if (rx_msg.screen == BTN_1) {
					UIColor_ShowPotentiometer(rx_msg.val1, rx_msg.raw);
				} else if (rx_msg.screen == BTN_2) {
					UIColor_ShowBMP280(rx_msg.val1, rx_msg.val2, rx_msg.is_ok);
				} else if (rx_msg.screen == BTN_3) {
					UIColor_ShowDS18B20(rx_msg.val1, rx_msg.is_ok);
				}
				xSemaphoreGive(xSpiMutex);
			}
		}
	}
	/* USER CODE END StartTaskUI */
}

/**
 * @brief  Period elapsed callback in non blocking mode
 * @note   This function is called  when TIM4 interrupt took place, inside
 * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
 * a global variable "uwTick" used as application time base.
 * @param  htim : TIM handle
 * @retval None
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
	/* USER CODE BEGIN Callback 0 */

	/* USER CODE END Callback 0 */
	if (htim->Instance == TIM4) {
		HAL_IncTick();
	}
	/* USER CODE BEGIN Callback 1 */

	/* USER CODE END Callback 1 */
}

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
	/* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1) {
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
