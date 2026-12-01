#ifndef PS2_KEYBOARD_TO_LCD_H
#define	PS2_KEYBOARD_TO_LCD_H

#include <xc.h> 

#ifdef	__cplusplus
extern "C" {
#endif /* __cplusplus */
    
#define MAXBUFFERSIZE 16 // I am aware that the main .c file for this associated header file
    // also has the maxbuffersize defined and that its a double definition.
    // I was running out of time and needed to push the changes ASAP
    // during debugging that will be fixed.
void printConvertedStr (const char * str);
void processBytes(int buffer_indx);
void init_timer_3 (void);
void init_buffer(void);
void __attribute__((__interrupt__, __auto_psv__)) _T3Interrupt(void); // i put the interrupt here just in case.
#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif	/* PS2_KEYBOARD_TO_LCD_H */

