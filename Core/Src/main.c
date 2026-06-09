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
#include "dma.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "fremaster.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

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
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
extern void initialise_monitor_handles(void);
#include <errno.h>
 int _kill(int pid, int sig) { errno = EINVAL; return -1; }
 int _getpid(void)           { return 1; }

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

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
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */
  initialise_monitor_handles();
  setvbuf(stdout, NULL, _IONBF, 0);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	char line[64];
	printf("FreeMASTER console ready\r\n");

	while (1) {
		printf("> ");
		if (fgets(line, sizeof(line), stdin) == NULL)
			continue;

		/* Strip newline */
		line[strcspn(line, "\r\n")] = '\0';
		if (strlen(line) == 0)
			continue;

		if (strcmp(line, "LISTEN") == 0) {
			printf("Listening 3s...\r\n");
			uint32_t t = HAL_GetTick();
			uint8_t b;
			while (HAL_GetTick() - t < 3000) {
				if (HAL_UART_Receive(&huart1, &b, 1, 10) == HAL_OK)
					printf("%02X ", b);
			}
			printf("\r\nDone\r\n");
			continue;
		}

		if (strcmp(line, "PING") == 0) {
			printf("Heartbeat: %s\r\n", FM_Heartbeat() ? "OK" : "FAIL");
			continue;
		}

		if (strcmp(line, "READ") == 0) {
			float spd = FM_ReadSpeed();
			if (spd >= 0)
				printf("Speed: %.1f km/h\r\n", spd);
			else
				printf("Read failed\r\n");
			continue;
		}

		if (strcmp(line, "LOOPBACK") == 0) {
		      uint8_t tx = 0xAA, rx = 0;
		      huart1.ErrorCode = HAL_UART_ERROR_NONE;
		      huart1.RxState   = HAL_UART_STATE_READY;
		      HAL_UART_Transmit(&huart1, &tx, 1, 100);
		      HAL_StatusTypeDef s = HAL_UART_Receive(&huart1, &rx, 1, 200);
		      printf("LOOPBACK: TX=0x%02X RX=0x%02X status=%d\r\n", tx, rx, (int)s);
		      continue;
		  }

		if (strcmp(line, "SIMRST") == 0) {
		      printf("Resetting SIM800L...\r\n");
		      HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET); /* RST LOW */
		      HAL_Delay(200);
		      HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);   /* RST HIGH */
		      printf("Waiting for boot...\r\n");
		      HAL_Delay(3000);

		      /* Listen for boot messages at 9600 */
		      huart1.Init.BaudRate = 9600;
		      HAL_UART_Init(&huart1);

		      uint8_t b;
		      uint32_t t = HAL_GetTick();
		      printf("Boot: ");
		      while (HAL_GetTick() - t < 3000) {
		          if (HAL_UART_Receive(&huart1, &b, 1, 50) == HAL_OK) {
		              if (b >= 32 && b < 127) printf("%c", b);
		              else printf("[%02X]", b);
		          }
		      }
		      printf("\r\nDone\r\n");

		      huart1.Init.BaudRate = 38400;
		      HAL_UART_Init(&huart1);
		      continue;
		  }

		 if (strncmp(line, "AT:", 3) == 0) {
		      uint32_t bauds[] = {9600, 115200, 57600, 38400};
		      char *cmd = line + 3;

		      for (int b = 0; b < 4; b++) {
		          huart1.Init.BaudRate = bauds[b];
		          HAL_UART_Init(&huart1);
		          printf("BRR @ %lu = 0x%04lX\r\n", bauds[b], USART1->BRR);
		          HAL_Delay(10);

		          HAL_UART_Transmit(&huart1, (uint8_t*)cmd, strlen(cmd), 100);
		          HAL_UART_Transmit(&huart1, (uint8_t*)"\r\n", 2, 100);

		          volatile uint32_t sr = USART1->SR;
		          volatile uint32_t dr = USART1->DR;
		          (void)sr; (void)dr;
		          huart1.ErrorCode = HAL_UART_ERROR_NONE;
		          huart1.RxState   = HAL_UART_STATE_READY;

		          uint8_t resp[128];
		          uint8_t rlen = 0;
		          while (rlen < sizeof(resp)) {
		              if (HAL_UART_Receive(&huart1, &resp[rlen], 1, 1000) != HAL_OK) break;
		              rlen++;
		          }

		          if (rlen > 0) {
		              printf("AT RX @%lu: ", bauds[b]);
		              for (uint8_t i = 0; i < rlen; i++) {
		                  if (resp[i] >= 32 && resp[i] < 127) printf("%c", resp[i]);
		                  else printf("[%02X]", resp[i]);
		              }
		              printf("\r\n");
		              break;
		          } else {
		              printf("No response @ %lu baud\r\n", bauds[b]);
		          }
		      }

		      huart1.Init.BaudRate = 38400;
		      HAL_UART_Init(&huart1);
		      continue;
		  }

		/* Raw hex frame */
		uint8_t frame[32];
		uint8_t flen = 0;
		char *tok = strtok(line, " ");
		while (tok && flen < sizeof(frame)) {
			frame[flen++] = (uint8_t) strtol(tok, NULL, 16);
			tok = strtok(NULL, " ");
		}
		if (flen == 0)
			continue;

		printf("TX: ");
		for (uint8_t i = 0; i < flen; i++)
			printf("%02X ", frame[i]);
		printf("\r\n");

		HAL_UART_Transmit(&huart1, frame, flen, 100);

		volatile uint32_t sr = USART1->SR;
		volatile uint32_t dr = USART1->DR;
		(void) sr;
		(void) dr;
		huart1.ErrorCode = HAL_UART_ERROR_NONE;
		huart1.RxState = HAL_UART_STATE_READY;

		uint8_t resp[64];
		uint8_t rlen = 0;
		while (rlen < sizeof(resp)) {
			if (HAL_UART_Receive(&huart1, &resp[rlen], 1, 1500) != HAL_OK)
				break;
			rlen++;
		}

		printf("RX: ");
		if (rlen == 0)
			printf("(timeout)\r\n");
		else {
			for (uint8_t i = 0; i < rlen; i++)
				printf("%02X ", resp[i]);
			printf("\r\n");
		}

	/* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */


  /* USER CODE END 3 */
}

}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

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
