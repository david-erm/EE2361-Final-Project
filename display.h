#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

// pin config
#define DISPLAY_CS _LATA2
#define DISPLAY_DC _LATA3
#define DISPLAY_RST _LATA4
#define DISPLAY_BL _LATB4

#define DISPLAY_WIDTH 320
#define DISPLAY_HEIGHT 240
//TODO(david): implement string size function

// Configures SPI2 for communicating with a ILI9341 display controller
void display_init(void);

// Resets display
void display_reset(void);

// Begins a draw
// This means configuring spi to 16 bit mode and setting dc to data and cs to active.
void display_start_draw(void);

// End Draw
// Resets spi to 8 bit and dc and cs to command and low respectively.
void display_end_draw(void);

void display_set_cursor(uint16_t x, uint16_t y);

void display_set_character_cell(uint16_t x, uint16_t y);

void display_set_window(uint16_t xstart, uint16_t ystart, uint16_t xend, uint16_t yend);

void display_write_pixel(uint16_t color);

void display_clear(uint16_t color, uint16_t xpixels, uint16_t ypixels);

//TODO(david): maybe make an enum of common cmd values?
void display_cmd(uint8_t dc, uint8_t cmd);

void display_string(const uint8_t *str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t scale);

void display_character(uint8_t c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t scale);

void display_set_brightness(uint16_t brightness);

#endif
