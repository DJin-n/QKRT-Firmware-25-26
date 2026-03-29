#include "uart.h"
#include <string.h>

// ==========================
// Basic wrappers
// ==========================

HAL_StatusTypeDef uart_transmit(uint8_t *data, uint16_t size, uint32_t timeout)
{
    return HAL_UART_Transmit(&huart1, data, size, timeout);
}

HAL_StatusTypeDef uart_print(char *msg)
{
    return HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), 100);
}