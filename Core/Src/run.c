#include "run.h"

#include "gpio.h"
#include "spi.h"
#include "uart.h"
#include "ltc.h"

#include <stdio.h>

static uint16_t pack_voltage = 0;
static uint16_t cell_voltages[9] = {0};
static uint32_t last_tx = 0;


void run_init(void)
{
    // LTC CS idle high
    gpio_cs_high();
}


void run_loop(void)
{
    // Charge / discharge control
    if (discharge)
    {
        gpio_set_discharge();
    }
    else
    {
        gpio_set_charge();
    }

    // Periodic transmit (every 20 ms)
    if (HAL_GetTick() - last_tx > 20)
    {
        last_tx = HAL_GetTick();

        // Read voltages
        ltc_wakeup();
        ltc_send_command(0x03, 0x60);   // ADCV
        HAL_Delay(2);

        ltc_read_all_cells(cell_voltages);

        pack_voltage = 0;
        for (int i = 0; i < 9; ++i)
        {
            pack_voltage += cell_voltages[i];
        }

        // Send over UART
        char msg[32];
        int len = snprintf(msg, sizeof(msg), "$V,%u,%u\r\n", pack_voltage, discharge);

        uart_transmit((uint8_t*)msg, len, 10);
    }
}