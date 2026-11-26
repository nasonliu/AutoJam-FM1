// SPDX-License-Identifier: GPL-3.0-only
// The BSP's fm1_lcd_wait consumes this completion flag. Polling leaves it set.
static inline int fm1_lcd_transfer_done(void) { return (FM1_LCD_SPI_CON & 0x8000u) != 0; }
