#include "spi.h"

// ==========================
// Basic wrappers
// ==========================

HAL_StatusTypeDef spi_transmit(uint8_t *data, uint16_t size, uint32_t timeout)
{
    return HAL_SPI_Transmit(&hspi1, data, size, timeout);
}

HAL_StatusTypeDef spi_transmit_receive(uint8_t *tx, uint8_t *rx, uint16_t size, uint32_t timeout)
{
    return HAL_SPI_TransmitReceive(&hspi1, tx, rx, size, timeout);
}