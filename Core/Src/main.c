/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Traffic Light + Pedestrian + Motor Control with UART
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "lcd16x2.h"
#include "string.h"

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim3;
UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
unsigned int switchstate = 0;
uint8_t pedestrian = 0;
uint8_t rx;   // UART receive buffer

/* USER CODE END PV */

/* Function Prototypes -------------------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM3_Init(void);
static void MX_USART1_UART_Init(void);

/* USER CODE BEGIN PFP */
/* --- Motor control functions --- */
void Motor_Clockwise(void)
{
    HAL_GPIO_WritePin(IN1_GPIO_Port, IN1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(IN2_GPIO_Port, IN2_Pin, GPIO_PIN_RESET);
}

void Motor_Anticlockwise(void)
{
    HAL_GPIO_WritePin(IN1_GPIO_Port, IN1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(IN2_GPIO_Port, IN2_Pin, GPIO_PIN_SET);
}

void Motor_Stop(void)
{
    HAL_GPIO_WritePin(IN1_GPIO_Port, IN1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(IN2_GPIO_Port, IN2_Pin, GPIO_PIN_RESET);
}
/* USER CODE END PFP */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();

  lcd16x2_init_4bits(RS_GPIO_Port, RS_Pin, E_Pin,
                     D4_GPIO_Port, D4_Pin, D5_Pin, D6_Pin, D7_Pin);

  /* Enable UART interrupt receive */

  while (1)
     {
         /* === TRAFFIC LIGHT CONTROL === */

         // === RED ===
         HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
         HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);
         HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_RESET);

         pedestrian = 0;

         for(int i=10; i>0; i--)
         {
             lcd16x2_1stLine();
             lcd16x2_printf(" STOP        %2ds", i);

             switchstate = HAL_GPIO_ReadPin(SWITCH_GPIO_Port, SWITCH_Pin);
             if(switchstate == 0)
             {
                 pedestrian = 1;
             }

             HAL_Delay(1000);

             // UART polling inside RED phase
             if(HAL_UART_Receive(&huart1, &rx,1,10) == HAL_OK)
             {
                 if(rx == '1')
                 {
                     Motor_Clockwise();
                     char msg[] = "\r\n BARRIER OPEN EMERGENCY VEHICLES GO\r\n";
                     HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), 100);
                 }
                 else if(rx == '0')
                 {
                     Motor_Anticlockwise();
                     char msg[] = "\r\n BARRIER CLOSED NORAMAL VEHICLES GO\r\n";
                     HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), 100);
                 }
                 else
                     {
                         Motor_Stop(); // stop for invalid input
                         char msg[] = "\r\nInvalid Command -BARRIER STOPPED\r\n";
                         HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), 100);
                     }
                        rx = 0; // clear buffer

             }
         }

                           // === PEDESTRIAN GREEN (if button pressed) ===
         if(pedestrian == 1)
         {
             HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
             HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);
             HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_SET);

             for(int i=7; i>0; i--)
             {
                 lcd16x2_1stLine();
                 lcd16x2_printf("pedestrians GO%2ds", i);
                 HAL_Delay(1000);

                 // UART polling inside pedestrian phase
                 if(HAL_UART_Receive(&huart1, &rx, 1, 10) == HAL_OK)
                 {
                     if(rx == '1')
                     {
                         Motor_Clockwise();
                         char msg[] = "\r\nBARRIER OPEN EMERGENCY VEHICLES GO\r\n";
                         HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), 100);
                     }
                     else if(rx == '0')
                     {
                         Motor_Anticlockwise();
                         char msg[] = "\r\nBARRIER CLOSED NORAMAL VEHICLES GO\r\n";
                         HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), 100);
                     }
                     else
                      {
                             Motor_Stop(); // stop for invalid input
                             char msg[] = "\r\nInvalid Command -BARRIER STOPPED\r\n";
                             HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), 100);
                       }
                     rx = 0;
                 }
             }
             pedestrian = 0;
         }

                              // === YELLOW ===
         HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
         HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);
         HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_RESET);

         for(int i=5; i>0; i--)
         {
             lcd16x2_1stLine();
             lcd16x2_printf("READY        %2ds", i);
             HAL_Delay(1000);

             // UART polling inside YELLOW phase
             if(HAL_UART_Receive(&huart1, &rx, 1, 10) == HAL_OK)
             {
                 if(rx == '1')
                 {
                     Motor_Clockwise();
                     char msg[] = "\r\nBARRIER OPEN EMERGENCY VEHICLES GO\r\n";
                     HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), 100);
                 }
                 else if(rx == '0')
                 {
                     Motor_Anticlockwise();
                     char msg[] = "\r\nBARRIER CLOSED NORAMAL VEHICLES GO\r\n";
                     HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), 100);
                 }
                 else
                 {
                        Motor_Stop(); // stop for invalid input
                        char msg[] = "\r\nInvalid Command -BARRIER STOPPED\r\n";
                        HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), 100);
                  }
                 rx = 0;
             }
         }

                              // === GREEN ===
         HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
         HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);
         HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_SET);

         for(int i=10; i>0; i--)
         {
             lcd16x2_1stLine();
             lcd16x2_printf("VEHICLES GO  %2ds", i);
             HAL_Delay(1000);

             // UART polling inside GREEN phase
             if(HAL_UART_Receive(&huart1, &rx, 1, 10) == HAL_OK)
             {
                 if(rx == '1')
                 {
                     Motor_Clockwise();
                     char msg[] = "\r\n BARRIER OPEN EMERGENCY VEHICLES GO\r\n";
                     HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), 100);
                 }
                 else if(rx == '0')
                 {
                     Motor_Anticlockwise();
                     char msg[] = "\r\n BARRIER CLOSED NORAMAL VEHICLES GO\r\n";
                     HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), 100);
                 }
                 else
                 {
                         Motor_Stop(); // stop for invalid input
                         char msg[] = "\r\nInvalid Command -BARRIER STOPPED\r\n";
                         HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), 100);
                 }
                 rx = 0;
             }
         }
     }
 }

/* === UART Receive Callback === */


/* === System & Peripheral Initialization === */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_TIM3_Init(void)
{
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 15999;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 499;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  HAL_TIM_MspPostInit(&htim3);
}

static void MX_USART1_UART_Init(void)
{
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  // Default output low
  HAL_GPIO_WritePin(GPIOA, RS_Pin|E_Pin|LED1_Pin|LED2_Pin
                          |LED3_Pin|IN1_Pin|IN2_Pin, GPIO_PIN_RESET);

  HAL_GPIO_WritePin(GPIOB, D4_Pin|D5_Pin|D6_Pin|D7_Pin, GPIO_PIN_RESET);

  // Control pins
  GPIO_InitStruct.Pin = RS_Pin|E_Pin|LED1_Pin|LED2_Pin|LED3_Pin|IN1_Pin|IN2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = D4_Pin|D5_Pin|D6_Pin|D7_Pin;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  // Switch as input
  GPIO_InitStruct.Pin = SWITCH_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

void Error_Handler(void)
{
  __disable_irq();
  while (1) {}
}
