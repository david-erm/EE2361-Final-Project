#include <p24Fxxxx.h>
#include <xc.h>
#include "delay.h"
#include "display.h"
#include "ps2_ascii_lut.h"
#include "ps2_interface_lib.h"
#include "ps2_keyboard_to_lcd.h"

// PIC24FJ64GA002 Configuration Bit Settings
// CW1: FLASH CONFIGURATION WORD 1
#pragma config ICS = PGx1         // Comm Channel Select
#pragma config FWDTEN = OFF       // Watchdog Timer Enable
#pragma config GWRP = OFF         // General Code Segment Write Protect
#pragma config GCP = OFF          // General Code Segment Code Protect
#pragma config JTAGEN = OFF       // JTAG Port Enable

// CW2: FLASH CONFIGURATION WORD 2
#pragma config POSCMOD = NONE     // Primary Oscillator Select
#pragma config I2C1SEL = PRI      // I2C1 Pin Location Select
#pragma config IOL1WAY = OFF      // IOLOCK Protection
#pragma config OSCIOFNC = ON      // OSC2/CLKO/RC15 functions as port I/O
#pragma config FCKSM = CSECME     // Clock Switching and Monitor
#pragma config FNOSC = FRCPLL     // Oscillator Select

void setup(void) {
    CLKDIVbits.RCDIV = 0;
    AD1PCFG = 0x9fff;
    display_init();
    display_set_brightness(40000);
    display_clear(0x00, DISPLAY_WIDTH, DISPLAY_HEIGHT);

    init_buffer();
    ps2_interface_setup();
}

int main(void) {
    setup();
    while(1) {
        processBytes();
        // display_character(0xDB, 50, 80, 0xFFFF, 0x0000, 2);                      
        // delay_ms(250);
        // display_character('_', 50, 80, 0xFFFF, 0x0000, 2);                      
        // delay_ms(250);
    }
}
