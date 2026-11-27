/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "global.h"
#include "scheduler.h"
#include "software_timer.h"
#include "fsm_automatic.h"
#include "button.h"
#include "traffic_light.h"
#include "fsm_manual.h"
#include "dht20.h"
#include "lcd.h"
#include "fsm_tuning.h"
#include "uart_log.h"
/* USER CODE END Includes */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;
TIM_HandleTypeDef htim2;
UART_HandleTypeDef huart2;

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM2_Init(void);

/* USER CODE BEGIN PFP */
void button_reading(void);

/* Task 100 ms. LED PA5 tren board dung lam chi bao trang thai I2C:
 *   - LCD san sang                     : cham      (doi trang thai moi 1 s)
 *   - LCD khong thay, DHT20 van doc duoc: trung binh (moi 0.3 s)  -> bus I2C tot, loi rieng LCD (day/dia chi)
 *   - LCD khong thay, DHT20 cung khong  : rat nhanh (moi 0.1 s)  -> loi chung bus I2C (day SDA/SCL, nguon, .ioc) */
void task_heartbeat_led(void) {
    static uint8_t cnt = 0;
    uint8_t limit;

    if (lcd_is_ready() != 0u) {
        limit = 10u;
    } else if (dht20_is_valid() != 0u) {
        limit = 3u;
    } else {
        limit = 1u;
    }

    cnt++;
    if (cnt >= limit) {
        cnt = 0;
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
    }
}

/* One-shot task: chay DUNG 1 LAN o 3000 ms sau khi scheduler bat dau (Period = 0).
 * SCH_Dispatch_Tasks() se tu giai phong slot sau khi chay xong, khong chen lai vao hang doi. */
volatile uint8_t one_shot_done = 0;
void task_one_shot(void) {
    one_shot_done = 1;
    uart_logf("[one-shot] chay 1 lan luc ~3000 ms\r\n");
}

/* Task 3 s: neu LCD chua san sang (khoi dong that bai / mat ket noi) thi tim lai va khoi tao lai */
void task_lcd_recover(void) {
    if (lcd_is_ready() == 0u) {
        lcd_init();
    }
}

void lcd_update_display(void) {
    /* Che do tuning tu ve LCD trong fsm_tuning_display() */
    if (status == TUNE_RED || status == TUNE_AMBER || status == TUNE_GREEN) {
        return;
    }

    LcdLine_t line0, line1;
    lcd_line_begin(&line0);
    lcd_line_begin(&line1);

    if (status >= MAN_RED_GREEN && status <= MAN_AMBER_RED) {
        switch (status) {
            case MAN_RED_GREEN: lcd_line_str(&line0, "MAN: R1  -  G2  "); break;
            case MAN_RED_AMBER: lcd_line_str(&line0, "MAN: R1  -  A2  "); break;
            case MAN_GREEN_RED: lcd_line_str(&line0, "MAN: G1  -  R2  "); break;
            case MAN_AMBER_RED: lcd_line_str(&line0, "MAN: A1  -  R2  "); break;
            default:            lcd_line_str(&line0, "MANUAL MODE     "); break;
        }
    } else {
        lcd_line_str(&line0, "R1:");
        lcd_line_int(&line0, road1_countdown, 2, '0');
        lcd_line_str(&line0, "s   R2:");
        lcd_line_int(&line0, road2_countdown, 2, '0');
        lcd_line_str(&line0, "s");
    }

    lcd_line_str(&line1, "T:");
    if (dht20_is_valid()) {
        lcd_line_float(&line1, temperature, 1);
        lcd_line_str(&line1, "C H:");
        lcd_line_float(&line1, humidity, 1);
        lcd_line_str(&line1, "%");
    } else {
        lcd_line_str(&line1, "--.-C H:--.-%");
    }

    lcd_show_line(0, &line0);
    lcd_show_line(1, &line1);
}
/* USER CODE END PFP */

int main(void)
{
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();

  /* USER CODE BEGIN 2 */
  SCH_Init();
  dht20_init();
  lcd_init();

  SCH_Add_Task(button_reading,     0,   10);
  SCH_Add_Task(timerRun,           0,   10);
  SCH_Add_Task(fsm_automatic_run,  10,  10);
  SCH_Add_Task(fsm_manual_run,     10,  10);
  SCH_Add_Task(fsm_tuning_run,     10,  10);
  SCH_Add_Task(dht20_process,      20,  10);
  SCH_Add_Task(lcd_update_display, 50,  250);
  SCH_Add_Task(task_heartbeat_led, 0,   100);
  SCH_Add_Task(task_lcd_recover,   1000, 3000);
  SCH_Add_Task(dht20_start,        100, 2000);
  SCH_Add_Task(task_one_shot,      3000, 0);     /* one-shot: Delay 3000 ms, Period 0 */

  HAL_TIM_Base_Start_IT(&htim2);
  /* USER CODE END 2 */

  while (1)
  {
    SCH_Dispatch_Tasks();
  }
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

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

static void MX_I2C1_Init(void)
{
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_TIM2_Init(void)
{
  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* f_TIM2 = 64 MHz (APB1 = 32 MHz, bo nhan x2)
   * T = (PSC+1)*(ARR+1)/f = 6400 * 100 / 64 MHz = 10 ms
   * NHO sua cung gia tri trong file .ioc: Prescaler = 6399, Counter Period = 99 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 6399;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 99;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_USART2_UART_Init(void)
{
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOB, TL2_B_Pin|TL1_A_Pin|TL2_A_Pin|TL1_B_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);

  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = TL2_B_Pin|TL1_A_Pin|TL2_A_Pin|TL1_B_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = BTN_3_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BTN_3_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = BTN_1_Pin|BTN_2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = BTN_4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BTN_4_GPIO_Port, &GPIO_InitStruct);

  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM2) {
        timerTick();     /* dem tick that cho software timer (khong bi tre khi LCD/I2C chiem CPU) */
        SCH_Update();    /* O(1) */
    }
}
/* USER CODE END 4 */

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
}
#endif /* USE_FULL_ASSERT */