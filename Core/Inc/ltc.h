#ifndef LTC_H
#define LTC_H

#include <stdint.h>

// Core functions
void ltc_wakeup(void);
void ltc_send_command(uint8_t cmd0, uint8_t cmd1);
void ltc_read_all_cells(uint16_t *cells);

// Internal helpers (still exposed for now)
uint16_t ltc_pec15_calc(uint8_t len, uint8_t *data);

#endif