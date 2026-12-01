/*
 * File:   ps2.c
 * Author: aruna
 *
 * Created on November 9, 2026, 5:29 PM
 */
#include "xc.h"
#include "delay.h"
#include "ps2_interface_lib.h"
#include "display.h"
#include "ps2_keyboard_to_lcd.h"
// I am working on the software input translation + hardware output display side of things.
// all I need to do is to take ralights input
// and pass it to david's display_cmd
// void display_cmd(uint8_t dc, uint8_t cmd) {

#define MAXBUFFERSIZE 16 // in a sentence, what are the chances someone is typing a 15 letter word? 
// this gives enough time for the buffer to process and circulate new words.
// the 15 letters will process in nanoseconds and be ready for the next word.
// and even if you type in a 20 letter word, the circular buffer
// will be able to account for that by 
// volatile long int start_of_buffer = 0; // we need this because the start of the buffer
// volatile long int end_of_buffer = 0; // we need this to check if the ending element of the output translation buffer is null
// volatile char processed_character = " ";
volatile char buffer_of_chars[MAXBUFFERSIZE]; // circ buff
// volatile long int processing_buffer[];
volatile int buffer_indx;
// first, you call init buffer
// then you call init_timer_3
// then you call process bytes
// once the timer is done, it goes to interrupt which calls the print string functionand prints out the items that were in 
// the buffer at that time.
/*
 Method:
 Purpose:
 Parameters:
 Returns:
 */
void init_buffer(void) {
    int i ; // clear up the buffer so that it doesn't have junk values. the only issue is that it may print null characters.
    for (i = 0; i < MAXBUFFERSIZE; i++)
    {
        buffer_of_chars[i] = '\0';
    }
}
/*
 Method:
 Purpose:
 Parameters:
 Returns:
 */
void init_timer_3 (void) { // use timer3
    TMR3 = 0;
    T3CON = 0;
    T3CONbits.TCKPS = 0b00; // no presecaler needed for one second.
    PR3= 1599; // i am going to send out the output every 0.1 millisecond.
    _T3IF = 0; // turn off flag
    _T3IE = 0; // turn off interrupt
    _T3IE = 1; // turn on interrupt
    T3CONbits.TON = 1; // turn on timer
}
//void putVal (int newValue) { // putval and process bytes do the same thing.
//    int ovChecker = buffer_indx + 1;
//    if (ovChecker > MAXBUFFERSIZE - 1)  { // if we have 16 and the next one will overflow
//        buffer_indx = buffer_indx % MAXBUFFERSIZE; // 16 % 15 = 1
//    }
//    buffer_of_chars[buffer_indx++] = newValue; // i get it. it's where the new value will always go; 1 more than the previous one.
//}
/*
 Method:
 Purpose:
 Parameters:
 Returns:
 */
void processBytes(int buffer_indx){ // take the bits from input and convert them to output
    // q, 1, z
    // i need the buffer + the index that it's at right now.
   // im going to use polling for that part.   
    // convert his scan code to ASCII? what am i expecting?

    char rawbyte = '\0';
    char processed;
    int ovChecker = buffer_indx + 1; // circ buffer logic
    if (ovChecker > MAXBUFFERSIZE - 1)  { // if we have 1023 and the next one will overflow
           buffer_indx = buffer_indx % MAXBUFFERSIZE;
    }
    while (rawbyte != 0x80) {
        // scan in the raw byte
        // do processing here of input buffer at i, depending on what his scan code is.
        if (rawbyte == 0x15) {
            processed = 'q';
        }
        else if (rawbyte = 0x16) {
            processed = '1';
        }
        else if (rawbyte = 0x1A) {
            processed = 'z';
        }                // once done processing, assign that value to temp.
        buffer_of_chars[buffer_indx] = processed; // send the processed items to the buffer_of_chars
        rawbyte = '\0'; // reset the raw byte. it's already processed.
        processed = '\0';
        buffer_indx++; // move on to the next element
        // the only issue with this right now is that it will write the end of buffer character. will fix this as we go.
    }
    // once done, send it to printConvertedStr characters, to david's method
}
/*
 Method:
 Purpose:
 Parameters:
 Returns:
 */
void printConvertedStr (const char * buffer_of_chars) { // 
    display_string(buffer_of_chars, 50, 0, 0xF000, 0xF000, 2);
}
/*
 Method:
 Purpose:
 Parameters:
 Returns:
 */
void __attribute__((__interrupt__, __auto_psv__)) _T3Interrupt(void) { // we need to send the outputs on a timer.
    _T3IF = 0;
    printConvertedStr(buffer_of_chars);
}
