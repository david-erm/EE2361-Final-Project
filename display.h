#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

// pin config
#define DISPLAY_CS _LATA2
#define DISPLAY_DC _LATA3
#define DISPLAY_RST _LATB4
#define DISPLAY_BL _LATA4

#define DISPLAY_WIDTH 320
#define DISPLAY_HEIGHT 240

// Configures SPI2 for communicating with a ILI9341 display controller
void display_init(void);
void display_reset(void);
void display_start_draw(void);
void display_end_draw(void);
void display_set_cursor(uint16_t x, uint16_t y);
void display_set_character_cell(uint16_t x, uint16_t y);
void display_write_pixel(uint16_t color);
void display_clear(uint16_t color);
void display_cmd(uint8_t dc, uint8_t cmd);
void display_string(const uint8_t *str, uint16_t x, uint16_t y);

#endif
