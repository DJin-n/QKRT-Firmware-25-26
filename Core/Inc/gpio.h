#ifndef GPIO_H
#define GPIO_H

#include "stm32l4xx_hal.h"

// Outputs
void gpio_set_charge(void);
void gpio_set_discharge(void);

// Chip select (LTC)
void gpio_cs_low(void);
void gpio_cs_high(void);

// External state
extern volatile uint8_t discharge;

#endif