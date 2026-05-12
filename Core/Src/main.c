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
#include "tim.h"
#include "gpio.h"
#include "stm32f1xx_hal_flash.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "oled.h"
#include "hcsr04.h"
#include "uln2003.h"
#include <stdio.h>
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
uint8_t sr505_high_count = 0;  // SR505连续高电平计数
uint8_t motor_active = 0;      // 电机是否正在动作
uint8_t human_detected = 0;    // 是否检测到人体

// Flash存储地址（最后一页，假设是64KB Flash，地址0x0800FC00）
#define FLASH_STORAGE_ADDR  0x0801F800

// 设置界面相关变量
uint8_t setting_mode = 0;      // 0:正常模式 1:设置距离 2:设置高度 3:设置MQ2
uint8_t distance_threshold = 40;  // 距离阈值0-100
uint8_t height_threshold = 50;    // 高度阈值0-100
uint16_t mq2_threshold = 2000;    // MQ2阈值0-4500

// Flash数据结构
typedef struct {
    uint16_t magic;           // 魔术字，用于验证数据有效性
    uint8_t distance_thd;     // 距离阈值
    uint8_t height_thd;       // 高度阈值
    uint16_t mq2_thd;         // MQ2阈值
} FlashData_t;

#define FLASH_MAGIC  0x5AA5

// 按键标志
volatile uint8_t key1_flag = 0;
volatile uint8_t key2_flag = 0;
volatile uint8_t key3_flag = 0;

// 显示更新标志
uint8_t display_need_update = 1;
uint8_t last_setting_mode = 0xFF;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void Save_Thresholds_to_Flash(void);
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
  MX_TIM4_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
  // 从Flash读取阈值
  FlashData_t* flash_data = (FlashData_t*)FLASH_STORAGE_ADDR;
  if (flash_data->magic == FLASH_MAGIC) {
      distance_threshold = flash_data->distance_thd;
      height_threshold = flash_data->height_thd;
      mq2_threshold = flash_data->mq2_thd;
  }
  
  OLED_Init();
  OLED_Clear();
  ULN2003_Init();
  OLED_Refresh();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    // 按键处理
    if (key1_flag) {
        key1_flag = 0;
        // 如果从设置模式退出，保存阈值到Flash
        if (setting_mode > 0) {
            Save_Thresholds_to_Flash();
        }
        setting_mode++;
        if (setting_mode > 3) setting_mode = 0;
        display_need_update = 1;
    }
    if (key2_flag) {
        key2_flag = 0;
        if (setting_mode == 1 && distance_threshold > 0) distance_threshold--;
        else if (setting_mode == 2 && height_threshold > 0) height_threshold--;
        else if (setting_mode == 3 && mq2_threshold >= 100) mq2_threshold -= 100;
        if (setting_mode > 0) display_need_update = 1;
    }
    if (key3_flag) {
        key3_flag = 0;
        if (setting_mode == 1 && distance_threshold < 100) distance_threshold++;
        else if (setting_mode == 2 && height_threshold < 100) height_threshold++;
        else if (setting_mode == 3 && mq2_threshold <= 4400) mq2_threshold += 100;
        if (setting_mode > 0) display_need_update = 1;
    }
    
    // 模式判断
    if (setting_mode == 0) {
        // 正常模式
        // SR505检测
        if (HAL_GPIO_ReadPin(sr505_GPIO_Port, sr505_Pin) == GPIO_PIN_SET) {
            sr505_high_count++;
            if (sr505_high_count >= 5) {
                human_detected = 1;  // 标记检测到人体
                if (motor_active == 0) {
                    // 连续5次高电平，启动检测
                    motor_active = 1;
                    
                    // 启动HCSR04 CH1检测距离
                    HCSR04_Start();
                    HAL_Delay(200);
                    float distance1 = HCSR04_GetDistance();
                    
                    // 若距离小于阈值，转动电机90度
                    if (distance1 > 0 && distance1 < distance_threshold) {
                        ULN2003_Rotate(90);
                        HAL_Delay(1000);  // 等待1秒后可以复位
                        ULN2003_Rotate(-90);  // 可选：复位到原位
                    }
                    
                    motor_active = 0;
                }
            }
        } else {
            sr505_high_count = 0;  // 低电平重置计数
            human_detected = 0;    // 清除人体检测标记
        }
        
        // 正常显示距离和高度
        // 传感器1
        HCSR04_Start();
        HAL_Delay(200);
        float distance1 = HCSR04_GetDistance();
        
        // 传感器2
        HCSR04_Start2();
        HAL_Delay(200);
        float distance2 = HCSR04_GetDistance2();
        
        // 读取MQ2 ADC值
        HAL_ADC_Start(&hadc1);
        HAL_ADC_PollForConversion(&hadc1, 10);
        uint16_t mq2_value = HAL_ADC_GetValue(&hadc1);
        HAL_ADC_Stop(&hadc1);
        
        char buffer1[20], buffer2[20], buffer3[20];
        sprintf(buffer1, "%.1f", distance1);
        sprintf(buffer2, "%.1f", distance2);
        sprintf(buffer3, "%d", mq2_value);
        
        uint8_t* human_status = (uint8_t*)"no";
        if (human_detected) {
            human_status = (uint8_t*)"yes";
        }
        
        OLED_Clear();
        OLED_ShowString(0, 0, (uint8_t*)"Distance:", 8, 1);
        OLED_ShowString(60, 0, (uint8_t*)buffer1, 8, 1);
        OLED_ShowString(0, 8, (uint8_t*)"Height:", 8, 1);
        OLED_ShowString(45, 8, (uint8_t*)buffer2, 8, 1);
        OLED_ShowString(0, 16, (uint8_t*)"human:", 8, 1);
        OLED_ShowString(45, 16, human_status, 8, 1);
        OLED_ShowString(0, 24, (uint8_t*)"MQ2:", 8, 1);
        OLED_ShowString(30, 24, (uint8_t*)buffer3, 8, 1);
        OLED_Refresh();
        
        HAL_Delay(200);
        
        // 切换到正常模式时清除标志
        if (last_setting_mode != 0) {
            last_setting_mode = 0;
            display_need_update = 1;
        }
    } else {
        // 设置模式 - 只在需要时更新显示
        if (display_need_update || last_setting_mode != setting_mode) {
            char buffer[20];
            OLED_Clear();
            
            if (setting_mode == 1) {
                OLED_ShowString(0, 0, (uint8_t*)"Set Distance", 8, 1);
                sprintf(buffer, "Thd:%d", distance_threshold);
                OLED_ShowString(0, 16, (uint8_t*)buffer, 8, 1);
            } else if (setting_mode == 2) {
                OLED_ShowString(0, 0, (uint8_t*)"Set Height", 8, 1);
                sprintf(buffer, "Thd:%d", height_threshold);
                OLED_ShowString(0, 16, (uint8_t*)buffer, 8, 1);
            } else if (setting_mode == 3) {
                OLED_ShowString(0, 0, (uint8_t*)"Set MQ2", 8, 1);
                sprintf(buffer, "Thd:%d", mq2_threshold);
                OLED_ShowString(0, 16, (uint8_t*)buffer, 8, 1);
            }
            
            OLED_ShowString(0, 24, (uint8_t*)"KEY2- KEY3+", 8, 1);
            OLED_Refresh();
            
            display_need_update = 0;
            last_setting_mode = setting_mode;
        }
        HAL_Delay(50);
    }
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
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == KEY1_Pin) {
        key1_flag = 1;
    } else if (GPIO_Pin == KEY2_Pin) {
        key2_flag = 1;
    } else if (GPIO_Pin == KEY3_Pin) {
        key3_flag = 1;
    }
}

void Save_Thresholds_to_Flash(void)
{
    FlashData_t data;
    data.magic = FLASH_MAGIC;
    data.distance_thd = distance_threshold;
    data.height_thd = height_threshold;
    data.mq2_thd = mq2_threshold;
    
    HAL_FLASH_Unlock();
    
    // 擦除Flash页
    FLASH_EraseInitTypeDef erase_init;
    erase_init.TypeErase = FLASH_TYPEERASE_PAGES;
    erase_init.PageAddress = FLASH_STORAGE_ADDR;
    erase_init.NbPages = 1;
    uint32_t page_error;
    HAL_FLASHEx_Erase(&erase_init, &page_error);
    
    // 写入数据（按字写入）
    uint32_t* data_ptr = (uint32_t*)&data;
    for (uint8_t i = 0; i < sizeof(FlashData_t); i += 4) {
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, FLASH_STORAGE_ADDR + i, *data_ptr++);
    }
    
    HAL_FLASH_Lock();
}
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
