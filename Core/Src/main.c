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
#include "adc.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "dht11.h"
#include "i2c.h"
#include "light.h"
#include "oled.h"
#include "stepmotor.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define CURTAIN_IDLE       0    // 空闲
#define CURTAIN_OPENING    1    // 开启中
#define CURTAIN_CLOSING    2    // 关闭中
#define CURTAIN_OPENED     3    // 已开启（你要的 3）
#define CURTAIN_CLOSED     4    // 已关闭（你要的 4）

// W25Q128 片选引脚（PB12）
#define FL_CS_PIN          GPIO_PIN_12
#define FL_CS_PORT         GPIOB
#define FL_CS_HIGH()       HAL_GPIO_WritePin(FL_CS_PORT, FL_CS_PIN, GPIO_PIN_SET)
#define FL_CS_LOW()        HAL_GPIO_WritePin(FL_CS_PORT, FL_CS_PIN, GPIO_PIN_RESET)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
#define DEVICE_ID "FWC442"   // 每套设备必须唯一
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
// SPI 读写函数（不动）
uint8_t W25Q_SPI_RW(uint8_t data)
{
  uint8_t rx_data;
  HAL_SPI_TransmitReceive(&hspi2, &data, &rx_data, 1, 100);
  return rx_data;
}

// 等待 W25Q 不忙（必须加！）
void W25Q_WaitBusy(void)
{
  uint8_t sta = 0;
  FL_CS_LOW();
  W25Q_SPI_RW(0x05); // 读状态寄存器
  do
  {
    sta = W25Q_SPI_RW(0xFF);
  } while ((sta & 0x01) == 1); // 等待 BUSY 位清 0
  FL_CS_HIGH();
}

// 扇区擦除（必须加！）
void W25Q_EraseSector(void)
{
  FL_CS_LOW();
  W25Q_SPI_RW(0x06); // 写使能
  FL_CS_HIGH();

  FL_CS_LOW();
  W25Q_SPI_RW(0x20); // 扇区擦除
  W25Q_SPI_RW(0x00);
  W25Q_SPI_RW(0x00);
  W25Q_SPI_RW(0x00);
  FL_CS_HIGH();

  W25Q_WaitBusy(); // 等待擦除完成
}

// 写入窗帘状态到 Flash（修好版）
void W25Q_WriteCurtain(uint8_t state)
{
  W25Q_EraseSector(); // 先擦除！！！关键！！

  FL_CS_LOW();
  W25Q_SPI_RW(0x06); // 写使能
  FL_CS_HIGH();

  FL_CS_LOW();
  W25Q_SPI_RW(0x02); // 页写
  W25Q_SPI_RW(0x00); // 地址 0
  W25Q_SPI_RW(0x00);
  W25Q_SPI_RW(0x00);
  W25Q_SPI_RW(state);
  FL_CS_HIGH();

  W25Q_WaitBusy(); // 等待写完
}

// 从 Flash 读取窗帘状态（修好版）
uint8_t W25Q_ReadCurtain(void)
{
  uint8_t state;
  FL_CS_LOW();
  W25Q_SPI_RW(0x03); // 读数据
  W25Q_SPI_RW(0x00);
  W25Q_SPI_RW(0x00);
  W25Q_SPI_RW(0x00);
  state = W25Q_SPI_RW(0xFF);
  FL_CS_HIGH();

  return state; // 读操作绝对不要加 0x04！
}
uint8_t kk = 0;  // 电机控制变量
extern uint8_t cmd;  // 串口接收命令变量
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
	uint8_t curtain_state;  // <--- 只加这一行！窗帘状态（3=已开 4=已关）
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
  MX_ADC1_Init();
  MX_TIM2_Init();
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  MX_SPI2_Init();
  /* USER CODE BEGIN 2 */
	HAL_ADCEx_Calibration_Start(&hadc1);
	DHT11_Init();
	OLED_Init();
	OLED_Clear();
	OLED_ShowName(40,0);
	MOTOR_Init();  // 初始化步进电机

	HAL_Delay(1000);
	curtain_state = W25Q_ReadCurtain(); // <--- 加这行
  if(curtain_state!=4 && curtain_state!=3) curtain_state=4;// <--- 加这行
	
	HAL_UART_Receive_IT(&huart2, &cmd, sizeof(cmd));//uart中断启动

	HAL_Delay(1000);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	float temp = 0;
	uint8_t humi = 0;
	volatile uint32_t light = 0;
	char upload_data[100];

	
	
  while (1)
  {		

		
		// 采集一次温湿度数据
		if(DHT11_Get(&temp, &humi) == 0)
		{
			// 如果采集温湿度数据成功，就上传云端
			sprintf(upload_data, "%s/sensor/dht11 %.1f_%u\n", DEVICE_ID, temp, humi);
			HAL_UART_Transmit(&huart2, (uint8_t*)upload_data, strlen(upload_data), 1000);
		}
		
		// 采集光照强度，并上传到云端
		light = Light_Get();
		sprintf(upload_data, "%s/sensor/light %d\n", DEVICE_ID, curtain_state);
		HAL_UART_Transmit(&huart2, (uint8_t*)upload_data, strlen(upload_data), 1000);
		
		// 其他传感器可以在这里扩展
		// ......
		
		// 采集周期为 2S
		HAL_Delay(2000);
		
    /* USER CODE END WHILE */

		switch(kk)
		{
			case 1: 
				  if(curtain_state!=3){
			    OLED_OpenWindow(0, 3);  // 显示正在打开窗帘
			    MOTOR_Direction_Angle(1, 0, 16000, 0);
			    HAL_Delay(2000);  // 等待2秒
			    OLED_NotWork(0, 3);  // 显示电机不工作
					OLED_ShowChar(80,3,' ',16);
					OLED_ShowChar(88,3,' ',16);
					curtain_state = 3;
          W25Q_WriteCurtain(curtain_state);
					}
			    break;
			case 2:
				  if(curtain_state!=4){
			    OLED_CloseWindow(0, 3);  // 显示正在关闭窗帘
			    MOTOR_Direction_Angle(0, 0, 16000, 0);
			    HAL_Delay(2000);  // 等待2秒
			    OLED_NotWork(0, 3);  // 显示电机不工作
					OLED_ShowChar(80,3,' ',16);
					OLED_ShowChar(88,3,' ',16);
					curtain_state = 4;
          W25Q_WriteCurtain(curtain_state);
					}
					break;
		}
		kk=0;
    /* USER CODE BEGIN 3 */
  }

  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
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
