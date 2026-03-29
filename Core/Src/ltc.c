#include "ltc.h"
#include "spi.h"
#include "gpio.h"

#include "stm32l4xx_hal.h"


// ==========================
// Wakeup
// ==========================

void ltc_wakeup(void)
{
    gpio_cs_low();
    HAL_Delay(1);
    gpio_cs_high();
}


// ==========================
// PEC15
// ==========================

uint16_t ltc_pec15_calc(uint8_t len, uint8_t *data)
{
    uint16_t remainder = 16;
    uint16_t polynomial = 0x4599;

    for (uint8_t i = 0; i < len; i++)
    {
        remainder ^= ((uint16_t)data[i] << 7);

        for (uint8_t bit = 0; bit < 8; bit++)
        {
            if (remainder & 0x4000)
                remainder = (remainder << 1) ^ polynomial;
            else
                remainder = (remainder << 1);
        }
    }

    return remainder << 1;
}


// ==========================
// Send command
// ==========================

void ltc_send_command(uint8_t cmd0, uint8_t cmd1)
{
    uint8_t tx[4];

    tx[0] = cmd0;
    tx[1] = cmd1;

    uint16_t pec = ltc_pec15_calc(2, tx);

    tx[2] = pec >> 8;
    tx[3] = pec & 0xFF;

    gpio_cs_low();
    spi_transmit(tx, 4, 100);
    gpio_cs_high();
}


// ==========================
// Read register group
// ==========================

static void ltc_read_register_group(uint8_t cmd0, uint8_t cmd1, uint16_t *cells)
{
    uint8_t tx[12] = {0};
    uint8_t rx[12] = {0};

    tx[0] = cmd0;
    tx[1] = cmd1;

    uint16_t pec = ltc_pec15_calc(2, tx);
    tx[2] = pec >> 8;
    tx[3] = pec & 0xFF;

    gpio_cs_low();
    spi_transmit_receive(tx, rx, 12, 100);
    gpio_cs_high();

    for (int i = 0; i < 3; i++)
    {
        cells[i] = rx[4 + (i * 2)] | (rx[5 + (i * 2)] << 8);
    }
}


// ==========================
// Read all cells
// ==========================

void ltc_read_all_cells(uint16_t *cells)
{
    ltc_read_register_group(0x00, 0x04, &cells[0]); // C1 C2 C3
    ltc_read_register_group(0x00, 0x06, &cells[3]); // C4 C5 C6
    ltc_read_register_group(0x00, 0x08, &cells[6]); // C7 C8 C9
}