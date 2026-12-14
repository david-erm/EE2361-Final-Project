
#include "xc.h"
#include "delay.h"
#include "ps2_interface_lib.h"
#include "display.h"
#include "ps2_keyboard_to_lcd.h"

// uint8_t = char data type/

// volatile char rawbyte = '\0';
// note that I am going to remove the buffer implemenetation for some reasons:
/*
 1. overflow of words may cause issues
 2. imagine a word that is longer than 15 characters. it will overflow into the next place.
 3. the overall logic. we want to see one key at a time, much like a word processor would show, rather than just having it in the buffer and then it just appears
    out of nowhere.
 */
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
 *        We read in the scan code. We need to convert that to a letter. If a scan code matches, that was the letter that was pressed. If not, the default is a null character.
 *        We send the processed letter.
 *        This loop repeats until a 0x80 character is encountered from the input buffer (the keyboard inputs).
 *        Once the end is reached, then the while loop is exited.
 *        The rawbyte is set to 0 because more values are not being scanned, and its good practice instead of having a stale value from before upon next execution.
 Parameters: void
 Returns: void
 */
void processBytes(void){ // take the bits from input and convert them to output
   // im going to use polling for that part.   
    uint8_t processed = '\0';
    uint8_t rawbyte = '\0';
    while (rawbyte != 0x80) { // while the ending code was not passed to me
        rawbyte = read_scan_code(); 
        // scan in the raw byte
        // do processing here of input buffer at i, depending on what his scan code is.
        if (rawbyte == 0x15) {
            processed = 'q'; 
        }
        else if (rawbyte == 0x16) {
            processed = '1';
        }
        else if (rawbyte == 0x1A) {
            processed = 'z';
        }  
        else if (rawbyte == 0x1B) {
            processed = 's';
        }  
        else if (rawbyte == 0x1C) {
            processed = 'a';
        }  
        else if (rawbyte == 0x1D) {
            processed = 'w';
        }  
        else if (rawbyte == 0x1E) {
            processed = '2';
        }  
        else if (rawbyte == 0x21) {
            processed = 'c';
        }    
        else if (rawbyte == 0x22) {
            processed = 'x';
        }
        else if (rawbyte == 0x23) {
            processed = 'd';
        }
        else if (rawbyte == 0x24) {
            processed = 'e';
        }
        else if (rawbyte == 0x25) {
            processed = '4';
        }   
        else if (rawbyte == 0x26) {
            processed = '3';
        }   
        else if (rawbyte == 0x29) {
            processed = ' ';
        }
        else if (rawbyte == 0x2A) {
            processed = 'v';
        } 
        else if (rawbyte == 0x2B) {
            processed = 'f';
        }
        else if (rawbyte == 0x2C) {
            processed = 't';
        }
        else if (rawbyte == 0x2D) {
            processed = 'r';
        }
        else if (rawbyte == 0x2E) {
            processed = '5';
        }
        else if (rawbyte == 0x31) {
            processed = 'n';
        }
        else if (rawbyte == 0x32) {
            processed = 'b';
        }
        else if (rawbyte == 0x33) {
            processed = 'h';
        }
        else if (rawbyte == 0x34) {
            processed = 'g';
        }
        else if (rawbyte == 0x35) {
            processed = 'y';
        }
        else if (rawbyte == 0x36) {
            processed = '6';
        }
        else if (rawbyte == 0x3A) {
            processed = 'm';
        }
        else if (rawbyte == 0x3B) {
            processed = 'j';
        }
        else if (rawbyte == 0x3C) {
            processed = 'u';
        }
        else if (rawbyte == 0x3D) {
            processed = '7';
        }
        else if (rawbyte == 0x3E) {
            processed = '8';
        }
        else if (rawbyte == 0x42) {
            processed = 'k';
        }
        else if (rawbyte == 0x43) {
            processed = 'i';
        }
        else if (rawbyte == 0x44) {
            processed = 'o';
        }
        else if (rawbyte == 0x45) {
            processed = '0';
        }
        else if (rawbyte == 0x46) {
            processed = '9';
        }
        else if (rawbyte == 0x4A) {
            processed = '/';
        }
        else if (rawbyte == 0x4B) {
            processed = '1';
        }
        else if (rawbyte == 0x4C) {
            processed = ';';
        }
        else if (rawbyte == 0x4D) {
            processed = 'p';
        }
        else if (rawbyte == 0x4E) {
            processed = '-';
        }
        else if (rawbyte == 0x52) {
            processed = '\'';
        }
        else if (rawbyte == 0x54) {
            processed = '[';
        }
        else if (rawbyte == 0x55) {
            processed = '=';
        }
        // else if (rawbyte == 0x5A) {
           //  processed = 0x0D; // enter
        // }
        else if (rawbyte == 0x5B) {
            processed = ']';
        }
        else if (rawbyte == 0x5D) {
            processed = '\\';
        }
       // else if (rawbyte == 0x66) {
         //   processed = 0x08;
        // } backspace
        
        else { // else if we have anything else besides 0x80
           processed = '\0'; // this is the default character, if none of the keys match or if nothing was pressed at all
        }
        printConvertedStr(processed); // send it all to the LCD.
    }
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
void printConvertedStr (uint8_t processed) { // 
    if (processed == 0) return;

    display_character(processed, x, y, 0xFFFF, 0x0000, 2); // display string should be able to handle the null character case. he needs to check for the null character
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
