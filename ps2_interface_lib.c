// PS/2 keyboard test for PIC24 (RB7 = CLK on INT0, RB8 = DATA)
// Receives scan codes by interrupt, and sends commands to the keyboard
// (needed by many USB/PS/2 combo keyboards, which wait for the host).

#define FCY 16000000UL          // FRCPLL with RCDIV = 0 -> 16 MIPS (must come before libpic30.h)

#include <xc.h>
#include <libpic30.h>           // __delay_us()
#include <stdint.h>
#include <stdbool.h>


// ---------------------------------------------------------------------
// Receive state (shared with the interrupts)
// ---------------------------------------------------------------------
volatile uint8_t buffer[256] = {0}; // circular buffer; 256 entries lets uint8_t indices wrap on their own
volatile uint8_t endPos = 0;        // write index
volatile uint8_t readPos = 0;       // read index

volatile uint8_t currByte = 0;
volatile uint8_t bitPos = 255;      // 255 = waiting for start bit, 0-7 data, 8 parity, 9 stop
volatile uint8_t parityCounter = 0;

// Debug counters (look at these in the debugger)
volatile uint16_t rxCount = 0;      // good frames received
volatile uint16_t txOkCount = 0;    // commands sent with keyboard ACK clocked
volatile uint16_t txFailCount = 0;  // commands that timed out
volatile uint8_t  lastBytes[16];    // most recent scan codes
volatile uint8_t  lastIdx = 0;


// ---------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------
void ps2_interface_setup(void){
    CLKDIVbits.RCDIV = 0;
    AD1PCFG = 0x9FFF;           // all pins digital

    _LATB7 = 0;                 // latches stay low; TRIS decides: 1 = released, 0 = driven low
    _LATB8 = 0;
    _TRISB7 = 1;
    _TRISB8 = 1;

    // INT0 on RB7 (CLK), falling edge
    _INT0IF = 0;
    _INT0EP = 1;
    _INT0IP = 6;
    _INT0IE = 1;

    // Timer 5: frame timeout (4000 ticks at 16 MHz = 250 us)
    TMR5 = 0;
    T5CONbits.TCKPS = 0;
    PR5 = 3999;
    T5CONbits.TON = 1;
    _T5IP = 7;
    _T5IE = 0;
    _T5IF = 0;
}

static void ps2_reset_frame(void){
    _T5IE = 0;
    currByte = 0;
    bitPos = 255;
    parityCounter = 0;
}


// ---------------------------------------------------------------------
// Interrupts
// ---------------------------------------------------------------------
void __attribute__((__interrupt__,__auto_psv__)) _INT0Interrupt(void){
    uint8_t dataBit = _RB8;

    _INT0IF = 0;
    TMR5 = 0;
    _T5IF = 0;                  // clear stale flag before enabling the timeout
    _T5IE = 1;

    if (bitPos < 8){
        currByte |= (uint8_t)(dataBit << bitPos++);
        parityCounter += dataBit;
    }
    else if (bitPos == 255){    // start bit (must be LOW)
        if (!dataBit){
            bitPos = 0;
            currByte = 0;
            parityCounter = 0;
        }
        else {
            ps2_reset_frame();
        }
    }
    else if (bitPos == 8){      // odd parity bit
        parityCounter += dataBit;
        if (parityCounter & 1){
            bitPos++;
        }
        else {
            ps2_reset_frame();
        }
    }
    else {                      // stop bit (must be HIGH)
        if (dataBit){
            uint8_t nextEnd = (uint8_t)(endPos + 1);
            if (nextEnd != readPos){
                buffer[endPos] = currByte;
                endPos = nextEnd;
            }
        }
        ps2_reset_frame();
    }
}

void __attribute__((__interrupt__,__auto_psv__)) _T5Interrupt(void){
    _T5IF = 0;
    ps2_reset_frame();
}


// ---------------------------------------------------------------------
// Receive helper
// ---------------------------------------------------------------------
uint8_t read_scan_code(void){
    if (readPos == endPos){
        return 0x80;    //unused scan code in PS/2 to signify that the buffer is empty
    }
    else {
        return(buffer[readPos++]);  //return actual scan code otherwise
    }
}


// ---------------------------------------------------------------------
// Transmit helper (host -> keyboard). Call from main only, never an ISR.
// Returns true if the keyboard clocked the byte and sent its ACK bit.
// ---------------------------------------------------------------------
#define PS2_TIMEOUT 300000UL    // loop count, roughly 15-20 ms per wait

static bool ps2_wait_clk(uint8_t level){
    uint32_t t = PS2_TIMEOUT;
    while (_RB7 != level){
        if (--t == 0) return false;
    }
    return true;
}

bool ps2_send_byte(uint8_t data){
    bool ok = false;
    uint8_t ones = 0;
    uint8_t i;
    uint8_t parity;
    uint8_t bit;
    uint32_t t;

    for (i = 0; i < 8; i++) ones += (uint8_t)((data >> i) & 1);
    parity = (ones & 1) ? 0 : 1;            // odd parity

    _INT0IE = 0;                // stop the receive ISR while we drive the bus
    ps2_reset_frame();

    _LATB7 = 0;
    _LATB8 = 0;
    _TRISB7 = 0;                // 1. pull CLK low
    __delay_us(150);            //    at least 100 us
    _TRISB8 = 0;                // 2. pull DATA low (start bit)
    __delay_us(5);
    _TRISB7 = 1;                // 3. release CLK: keyboard now generates the clock

    for (i = 0; i < 9; i++){    // 8 data bits (LSB first), then parity
        if (!ps2_wait_clk(0)) goto done;
        bit = (i < 8) ? (uint8_t)((data >> i) & 1) : parity;
        _TRISB8 = bit ? 1 : 0;  // 1 = release (high), 0 = drive low
        if (!ps2_wait_clk(1)) goto done;
    }

    if (!ps2_wait_clk(0)) goto done;
    _TRISB8 = 1;                // stop bit = release DATA

    t = PS2_TIMEOUT;            // keyboard ACK: it pulls DATA low
    while (_RB8){
        if (--t == 0) goto done;
    }
    if (!ps2_wait_clk(0)) goto done;
    if (!ps2_wait_clk(1)) goto done;
    ok = true;

done:
    _TRISB7 = 1;
    _TRISB8 = 1;
    ps2_reset_frame();
    _INT0IF = 0;                // clock edges during TX set this flag
    _INT0IE = 1;
    if (ok) txOkCount++; else txFailCount++;
    return ok;
}

