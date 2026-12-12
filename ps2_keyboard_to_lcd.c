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
// uint8_t = char data type/
// you can use a specific null character besides \0, choose a character that is not going to be sent by the hardware.
#define MAXBUFFERSIZE 16 // in a sentence, what are the chances someone is typing a 15 letter word? 
// this gives enough time for the buffer to process and circulate new words.
// the 15 letters will process in nanoseconds and be ready for the next word.
// and even if you type in a 20 letter word, the circular buffer
// will be able to account for that by 
volatile char buffer_of_chars[MAXBUFFERSIZE]; // circ buff
volatile int buffer_indx = 0;
volatile char rawbyte = '\0';
volatile int ovChecker = 0; // circ buffer logic
volatile int x = 0;
volatile int y = 0;


// first, you call init buffer
// then you call process bytes
// then process bytes will call the function to display a string.
/*
 Method: init_buffer
 Purpose: This method fills the buffer with a null value at each element.
 Parameters: void
 Returns: void
 */
void init_buffer(void) {
    int i ; // clear up the buffer so that it doesn't have junk values. the only issue is that it may print null characters.
    for (i = 0; i < MAXBUFFERSIZE; i++)
    {
        buffer_of_chars[i] = '\0';
    }
}
/*
 Method: processBytes
 Purpose: We are polling for the 0x80 character from the input buffer (that comes from the keyboard) of scan codes (keys on the keyboard = scan codes in hex). 
 *        That means the end of the input buffer has been reached.
 *        We read in the scan code. We need to convert that to a letter. If a scan code matches, that was the letter that was pressed. If not, the default is a semicolon.
 *        The default character is not put into the buffer to be sent to the LCD because the default is not a key, or it could be that a key wasn't even pressed.
 *        We put in the processed letter.
 *        This whole process repeats until a 0x80 character is encountered from the input buffer (the keyboard inputs).
 *        Once the end is reached, then the while loop is exited.
 *        The rawbyte is set to 0 because more values are not being scanned, and its good practice instead of having a stale value from before upon next execution.
 *        THIS buffer (the one that is to be sent to the LCD) is null terminated to indicate the end of the buffer. That way the LCD code knows when to stop printing.
 *        Then, the finalized buffer of keys that were pressed (all scan codes converted to letters) is sent to the printConvertedStr method.
 Parameters: void
 Returns: void
 */
void processBytes(void){ // take the bits from input and convert them to output
   // im going to use polling for that part.   
    char processed = '\0';
    while (rawbyte != 0x80) { // while the ending code was not passed to me
        // if (ovChecker > MAXBUFFERSIZE - 1)  { // if we have the overflow checker as greater than 15
           // buffer_indx = buffer_indx % MAXBUFFERSIZE; // wrap around the buffer index. start from 0.
        // }
        rawbyte = read_scan_code(); 
        // scan in the raw byte
        // do processing here of input buffer at i, depending on what his scan code is.
        if (rawbyte == 0x15) {
            processed = 'q'; 
            // buffer_of_chars[buffer_indx] = processed; // send the processed items to the buffer_of_chars
        }
        else if (rawbyte == 0x16) {
            processed = '1';
            // buffer_of_chars[buffer_indx] = processed; // send the processed items to the buffer_of_chars
        }
        else if (rawbyte == 0x1A) {
            processed = 'z';
            // buffer_of_chars[buffer_indx] = processed; // send the processed items to the buffer_of_chars
        }              
        else { // else if we have anything else besides 0x80
           processed = ';'; // this is the default character, if none of the keys match or if nothing was pressed at all
           // if nothing works, uncomment this: buffer_of_chars[buffer_indx] = processed;
        }
        processed = '\0'; // you can leave this here.
         //buffer_indx++; // move on to the next element
        // ovChecker = buffer_indx + 1; // overflow checking! this is just a flag.
        // the only issue with this right now is that it will write the end of buffer character. will fix this as we go.
    }
    // once done, send it to printConvertedStr characters, to david's method
    rawbyte = '\0'; // movoe this here to avoid the while statement not hitting 0x80.
    // buffer_of_chars[buffer_indx] = '\0'; // if we got here that means end of buffer character was reached rrom the keyboard, and so that means
    // at my CURRENT buffer_indx, I null-terminate it
    // and send it out
    printConvertedStr(processed); // send it all to the LCD.
    // buffer_indx = 0; ? do we reset this after? I am just going to leave that here.
    // add a line of code where the null is checked for   
}
/*
 * So far, there is bytes to read from buffer. In the future, add other methods to separately:
 * initialize
 * reset
 * print from buffer
 Instead of having a method call within a method, which can be risky (calling printConvertedStr inside processBytes()
 */
/*
 Method: printConvertedStr
 Purpose: This method takes in the processed buffer, and sends that to the LCD. The buffer is null terminated, so that means the end of the buffer
 *        (when to stop printing) is known.
 *        The buffer, along with other necessary information for the LCD (color, position, size of font) is sent to the LCD.
 Parameters: const char * (the pointer to the buffer)
 Returns: void
 */
void printConvertedStr (char processed) { // 
    display_character(processed, x, y, 0xF000, 0xF000, 2); // display string should be able to handle the null character case. he needs to check for the null character
    x = x + 16;
    if (x == 320) {
        y = y + 16; 
        x = 0;
    }
    
    if (y == 240)
    { 
        x = 0;
        y = 0;
        display_set_window(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
        display_clear(0x0000,DISPLAY_WIDTH,DISPLAY_HEIGHT);
    }
}


// note that I am going to remove the buffer implemenetation for some reasons:
/*
 1. overflow of words may cause issues
 2. imagine a word that is longer than 15 characters. it will overflow into the next place.
 3. the overall logic. we want to see one key at a time, much like a word processor would show, rather than just having it in the buffer and then it just appears
 * // out of nowhere.
 * 
 4. 
 5.
 */
