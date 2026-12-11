#include "display.h"

#include <stdint.h>
#include <string.h>
#include "xc.h"

#include "delay.h"
#include "font-8x8.c"

void display_pin_config(void) {
    DISPLAY_CS = 1;
    DISPLAY_DC = 1;
    DISPLAY_RST = 1;
    DISPLAY_BL = 1;
    
    TRISAbits.TRISA2 = 0; // CS
    TRISAbits.TRISA3 = 0; // DC
    TRISAbits.TRISA4 = 0; // RST
    TRISBbits.TRISB4 = 0; // BL

    TRISBbits.TRISB1 = 0; // SDO
    TRISBbits.TRISB3 = 0; // SCK

    __builtin_write_OSCCONL(OSCCON & 0xbf); // unlock PPS
    RPOR0bits.RP1R = 10; // RP2 = SDO2 
    RPOR1bits.RP3R = 11; // RP3 = SCK2OUT
    RPOR2bits.RP4R = 18; // RP4 = OC1
    __builtin_write_OSCCONL(OSCCON | 0x40); // lock   PPS

    T3CON = 0;
    T3CONbits.TCKPS = 0; // 8 pre-scalar
    PR3 = 65535;
    TMR3 = 0;
    IFS0bits.T3IF = 0;
    T3CONbits.TON = 1;

    OC1CON = 0;
    OC1R  = 3600;
    OC1RS = 3600;
    OC1CONbits.OCTSEL = 1;
    OC1CONbits.OCM = 0b110;
    
    SPI2CON1 = 0;
    SPI2CON1bits.MSTEN = 1;
    SPI2CON1bits.MODE16 = 0;
    SPI2CON1bits.CKE = 1;
    SPI2CON1bits.CKP = 0;

    SPI2CON1bits.SPRE = 0b111;
    SPI2CON1bits.PPRE = 0b11;

    SPI2CON2 = 0;
    SPI2CON2bits.SPIBEN = 1;

    SPI2STAT = 0;
    SPI2STATbits.SISEL = 0b101;    
    SPI2STATbits.SPIEN = 1;

    _SPI2IF = 0;
}

void display_set_brightness(uint16_t brightness) {
    OC1RS = brightness;
}

//TODO(david): could this be operated in away where the spi is always on 16 bit mode instead of 8 bit?
// Idea, send nop + command, data + data, data + nop
void display_cmd(uint8_t dc, uint8_t cmd) {
    DISPLAY_DC = dc;    
    DISPLAY_CS = 0;
    SPI2BUF = cmd;
    while(!_SPI2IF);
    _SPI2IF = 0;
    int temp = SPI2BUF;
    DISPLAY_CS = 1;
}

void display_reset(void) {
    DISPLAY_CS = 1;
    delay_ms(100);
    DISPLAY_RST = 0;
    delay_ms(100);
    DISPLAY_RST = 1;
    delay_ms(130);
}

//TODO(david): kill this function or add an api to write character by character (could be queue style)
void display_set_character_cell(uint16_t x, uint16_t y) {
    display_cmd(0, 0x2a);
    display_cmd(1, x>>8);
    display_cmd(1, x);
    const int xend = x + 7;
    display_cmd(1, xend>>8);
    display_cmd(1, xend&0xff);

    display_cmd(0, 0x2b);
    display_cmd(1, y>>8);
    display_cmd(1, y);
    const int yend = y + 7;
    display_cmd(1, yend>>8);
    display_cmd(1, yend&0xff);
}

void display_set_window(uint16_t xstart, uint16_t ystart, uint16_t xend, uint16_t yend) {
    display_cmd(0, 0x2a);
    display_cmd(1, xstart>>8);
    display_cmd(1, xstart);
    display_cmd(1, (xend-1)>>8);
    display_cmd(1, (xend-1));

    display_cmd(0, 0x2b);
    display_cmd(1, ystart>>8);
    display_cmd(1, ystart);
    display_cmd(1, (yend-1)>>8);
    display_cmd(1, (yend-1));
    
}

void display_set_cursor(uint16_t x, uint16_t y) {
    display_cmd(0, 0x2a);
    display_cmd(1, x>>8);
    display_cmd(1, x);
    display_cmd(1, (DISPLAY_WIDTH-1)>>8);
    display_cmd(1, (DISPLAY_WIDTH-1));

    display_cmd(0, 0x2b);
    display_cmd(1, y>>8);
    display_cmd(1, y);
    display_cmd(1, (DISPLAY_HEIGHT-1)>>8);
    display_cmd(1, DISPLAY_HEIGHT-1);
}

void display_string(const uint8_t* str, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t scale) {
    uint16_t len = strlen(str);

    // TODO(david): safeguard against the string overflowing the window 
    display_set_window(x, y, x+8*scale*len, y+8*scale);
    display_start_draw();
    // Because the writing window is a rectangle size of the sentence, we cant
    // rely on the auto wrapping of the writing window, so the sentence is written row by row of the sentence,
    // rather than by character by character
    // TODO(david): Scaling could probably be implemented smarter than this
    for (int i = 0; i < 8*scale; i++) {

        // FIX(david): Using len rather than strlen somehow breaks (maybe strlen takes enough time for smth to happen?)
        // adding scale multiply fixed it somehow
        for (int c = 0; c < len; c++) {   
            for (int j = 0; j < 8*scale; j++) {
                if (console_font_8x8[(str[c]*8)+(i/scale)] & (0x80 >> (j/scale))) {
                    display_write_pixel(fg);
                } else {
                    display_write_pixel(bg);
                }
            }   
        }
    }
    display_end_draw();
}

void display_character(uint8_t c, uint16_t x, uint16_t y, uint16_t fg, uint16_t bg, uint16_t scale) {

    // TODO(david): safeguard against the string overflowing the window 
    display_set_window(x, y, x+8*scale, y+8*scale);
    display_start_draw();
    // Because the writing window is a rectangle size of the sentence, we cant
    // rely on the auto wrapping of the writing window, so the sentence is written row by row of the sentence,
    // rather than by character by character
    // TODO(david): Scaling could probably be implemented smarter than this
    for (int i = 0; i < 8*scale; i++) {
            for (int j = 0; j < 8*scale; j++) {
                if (console_font_8x8[c*8+(i/scale)] & (0x80 >> (j/scale))) {
                    display_write_pixel(fg);
                } else {
                    display_write_pixel(bg);
                }
            }   
    }
    display_end_draw();
}

void display_start_draw(void) {
    display_cmd(0, 0x2c);
    DISPLAY_CS = 0;
    DISPLAY_DC = 1;    

    SPI2STATbits.SPIEN = 0;
    SPI2CON1bits.MODE16 = 1;
    SPI2STATbits.SPIEN = 1;
}

void display_end_draw(void) {
    while(!_SPI2IF && SPI2STATbits.SPIBEC>0);
    _SPI2IF = 0;
    

    SPI2STATbits.SPIEN = 0;
    SPI2CON1bits.MODE16 = 0;
    SPI2STATbits.SPIEN = 1;

    DISPLAY_CS = 1;
} 

void display_write_pixel(uint16_t color) {
    while(SPI2STATbits.SPIBEC == 7);
    SPI2BUF = color;
}

void display_clear(uint16_t color, uint16_t xpixels, uint16_t ypixels) {
    //TODO(david): this needs to make sure that the writing window is actually the entire screen. (maybe track the current window?)
    display_start_draw();

    for (int i = 0; i < xpixels; i++) {
        for (int j = 0; j < ypixels; j++) {
            display_write_pixel(color);
        }
    }

    display_end_draw();
}

void display_init(void) {
    display_pin_config();
    display_reset();

    // Ripped the init sequence from official driver
    // https://files.waveshare.com/upload/8/8d/LCD_Module_RPI_code.7z

    display_cmd(0, 0x11); // Sleep out
    delay_ms(120);

    display_cmd(0, 0xCF);
    display_cmd(1, 0x00);
    display_cmd(1, 0xC1);
    display_cmd(1, 0x30);

    display_cmd(0, 0xED);
    display_cmd(1, 0x64);
    display_cmd(1, 0x03);
    display_cmd(1, 0x12);
    display_cmd(1, 0x81);

    display_cmd(0, 0xE8);
    display_cmd(1, 0x85);
    display_cmd(1, 0x00);
    display_cmd(1, 0x79);

    display_cmd(0, 0xCB);
	  display_cmd(1, 0x39);
	  display_cmd(1, 0x2C);
	  display_cmd(1, 0x00);
	  display_cmd(1, 0x34);
	  display_cmd(1, 0x02);

	  display_cmd(0, 0xF7);
	  display_cmd(1, 0x20);

	  display_cmd(0, 0xEA);
    display_cmd(1, 0x00);
    display_cmd(1, 0x00);

    display_cmd(0, 0xC0);
    display_cmd(1, 0x1D);

    display_cmd(0, 0xC1);
    display_cmd(1, 0x12);

    display_cmd(0, 0xC5);
    display_cmd(1, 0x33);
    display_cmd(1, 0x3f);

    display_cmd(0, 0xC7);
    display_cmd(1, 0x92);

    display_cmd(0, 0x3a);
    display_cmd(1, 0x55);

    //!Important Addressing settings
    display_cmd(0, 0x36);
    display_cmd(1, 0xA8);

    display_cmd(0, 0xB1);
    display_cmd(1, 0x00);
    display_cmd(1, 0x12);

    display_cmd(0, 0xB6);
    display_cmd(1, 0x0A);
    display_cmd(1, 0xA2);

    display_cmd(0, 0x44);
    display_cmd(1, 0x02);

    display_cmd(0, 0xF2);
    display_cmd(1, 0x00);

    display_cmd(0, 0x26);
    display_cmd(1, 0x01);

    display_cmd(0, 0x26);
    display_cmd(1, 0x01);

    display_cmd(0, 0xE0);
	  display_cmd(1, 0x0F);
	  display_cmd(1, 0x22);
	  display_cmd(1, 0x1C);
	  display_cmd(1, 0x1B);
	  display_cmd(1, 0x08);
	  display_cmd(1, 0x0F);
	  display_cmd(1, 0x48);
	  display_cmd(1, 0xB8);
	  display_cmd(1, 0x34);
	  display_cmd(1, 0x05);
	  display_cmd(1, 0x0C);
	  display_cmd(1, 0x09);
	  display_cmd(1, 0x0F);
	  display_cmd(1, 0x07);
	  display_cmd(1, 0x00);

	  display_cmd(0, 0xE1);
	  display_cmd(1, 0x00);
	  display_cmd(1, 0x23);
	  display_cmd(1, 0x24);
	  display_cmd(1, 0x07);
	  display_cmd(1, 0x10);
	  display_cmd(1, 0x07);
	  display_cmd(1, 0x38);
	  display_cmd(1, 0x47);
	  display_cmd(1, 0x4B);
	  display_cmd(1, 0x0A);
	  display_cmd(1, 0x13);
	  display_cmd(1, 0x06);
	  display_cmd(1, 0x30);
	  display_cmd(1, 0x38);
	  display_cmd(1, 0x0F);

    display_cmd(0, 0x2a);
    display_cmd(1, 0);
    display_cmd(1, 0);
    display_cmd(1, (319)>>8);
    display_cmd(1, 319);

    display_cmd(0, 0x2b);
    display_cmd(1, 0);
    display_cmd(1, 0);
    display_cmd(1, (239)>>8);
    display_cmd(1, 239);

	  display_cmd(0, 0x29);
}
