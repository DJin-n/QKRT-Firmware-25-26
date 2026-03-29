#ifndef UART_H
#define UART_H

#include "stm32l4xx_hal.h"

// Handle
extern UART_HandleTypeDef huart1;

// Transmit raw
HAL_StatusTypeDef uart_transmit(uint8_t *data, uint16_t size, uint32_t timeout);

// Transmit string
HAL_StatusTypeDef uart_print(char *msg);

#endif