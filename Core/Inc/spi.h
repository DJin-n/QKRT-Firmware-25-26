#ifndef SPI_H
#define SPI_H

#include "stm32l4xx_hal.h"

// Handle
extern SPI_HandleTypeDef hspi1;

// Basic transmit
HAL_StatusTypeDef spi_transmit(uint8_t *data, uint16_t size, uint32_t timeout);

// Transmit + receive
HAL_StatusTypeDef spi_transmit_receive(uint8_t *tx, uint8_t *rx, uint16_t size, uint32_t timeout);

#endif