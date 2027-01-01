#ifndef FALLGUARD_BOARD_H
#define FALLGUARD_BOARD_H

#include "stm32h7xx_hal.h"
#include <stdbool.h>
#include <stddef.h>

extern I2C_HandleTypeDef hi2c1;
extern UART_HandleTypeDef huart2;

bool board_init(void);
void board_led_toggle(void);
void board_log(const char *message);
void board_log_n(const char *message, size_t length);

#endif
