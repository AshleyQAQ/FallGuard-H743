#include "board.h"
#include "fallguard_config.h"

I2C_HandleTypeDef hi2c1;
UART_HandleTypeDef huart2;

/* RM0433 Table 379: 100 kHz standard mode with a 16 MHz I2C kernel clock. */
#define I2C1_TIMING_16MHZ_100KHZ 0x30420F13UL

static bool clock_init(void) {
  RCC_ClkInitTypeDef clocks = {0};
  clocks.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                     RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2 |
                     RCC_CLOCKTYPE_D1PCLK1 | RCC_CLOCKTYPE_D3PCLK1;
  clocks.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  clocks.SYSCLKDivider = RCC_SYSCLK_DIV1;
  clocks.AHBCLKDivider = RCC_HCLK_DIV1;
  clocks.APB1CLKDivider = RCC_APB1_DIV4;
  clocks.APB2CLKDivider = RCC_APB2_DIV1;
  clocks.APB3CLKDivider = RCC_APB3_DIV1;
  clocks.APB4CLKDivider = RCC_APB4_DIV1;
  if (HAL_RCC_ClockConfig(&clocks, FLASH_LATENCY_0) != HAL_OK) {
    return false;
  }
  return HAL_RCC_GetPCLK1Freq() == 16000000UL;
}

static void led_init(void) {
  __HAL_RCC_GPIOC_CLK_ENABLE();
  GPIO_InitTypeDef pin = {0};
  pin.Pin = GPIO_PIN_13;
  pin.Mode = GPIO_MODE_OUTPUT_PP;
  pin.Pull = GPIO_NOPULL;
  pin.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &pin);
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
}

#if FG_ENABLE_UART_LOG
static bool uart_init(void) {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART2_CLK_ENABLE();
  GPIO_InitTypeDef pins = {0};
  pins.Pin = GPIO_PIN_2 | GPIO_PIN_3;
  pins.Mode = GPIO_MODE_AF_PP;
  pins.Pull = GPIO_PULLUP;
  pins.Speed = GPIO_SPEED_FREQ_LOW;
  pins.Alternate = GPIO_AF7_USART2;
  HAL_GPIO_Init(GPIOA, &pins);

  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  return HAL_UART_Init(&huart2) == HAL_OK;
}
#endif

static bool i2c_init(void) {
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_I2C1_CLK_ENABLE();
  GPIO_InitTypeDef pins = {0};
  pins.Pin = GPIO_PIN_8 | GPIO_PIN_9;
  pins.Mode = GPIO_MODE_AF_OD;
  pins.Pull = GPIO_PULLUP;
  pins.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  pins.Alternate = GPIO_AF4_I2C1;
  HAL_GPIO_Init(GPIOB, &pins);

  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = I2C1_TIMING_16MHZ_100KHZ;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
    return false;
  }
  return HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) == HAL_OK;
}

bool board_init(void) {
  HAL_Init();
  if (!clock_init()) {
    return false;
  }
  led_init();
#if FG_ENABLE_UART_LOG
  if (!uart_init()) return false;
#endif
  if (!i2c_init()) {
    return false;
  }
  return true;
}

void board_led_toggle(void) {
  HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
}

void board_log_n(const char *message, size_t length) {
#if FG_ENABLE_UART_LOG
  if (message != NULL && length != 0 && length <= UINT16_MAX) {
    (void)HAL_UART_Transmit(&huart2, (uint8_t *)message, (uint16_t)length, 100);
  }
#else
  (void)message;
  (void)length;
#endif
}

void board_log(const char *message) {
  if (message == NULL) {
    return;
  }
  size_t length = 0;
  while (message[length] != '\0') {
    ++length;
  }
  board_log_n(message, length);
}
