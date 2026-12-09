/*
 * File:   ps2_interface__lib.c
 * Author: raleigh
 *
 * Created on November 15, 2026, 2:38 PM
 */


#include "xc.h"


volatile uint8_t buffer[256] = {0}; //circular buffer for storing scan codes;
                                    //using a size of 256 allows for rollover without a bitmask
volatile uint8_t endPos = 0;    //circular buffer tail
volatile uint8_t readPos = 0;   //circular buffer head

volatile uint8_t currByte = 0;  
volatile uint8_t lastSentByte = 0;
volatile uint8_t bitPos = 255;  //start bit is considered position 255, wraps around to 0-7 for faster interrupt
volatile uint8_t parityCounter = 0; //counts each 1 to make parity detection easier

volatile uint8_t sendingByte = 0;   //set to 1 if code is being sent
volatile uint8_t sendAttempts = 0;  //tracks the number of attempts have been made to send a bit


uint8_t read_scan_code(void){
    if (readPos == endPos){
        return 0x80;    //unused scan code in PS/2 to signify that the buffer is empty
    }
    else {
        return(buffer[readPos++]);  //return actual scan code otherwise
    }
}

void send_scan_code(uint8_t outputByte){
    _IC1IE = 0;    //disable interrupt while pulling clock low
    _T5IE = 0;  //disable timer interrupt in case this function is called while receiving a byte
    
    currByte = outputByte;
    lastSentByte = outputByte;
    
    sendingByte = 1;
    bitPos = 0;
    parityCounter = 0;
    
    //pull clock low for ~200us
    TMR5 = 0;   //reset timer
    _T5IF = 0;
    _T5IE = 1;
    _TRISB7 = 0;    //pull clock low
}

void resend_scan_code(void){
    send_scan_code(lastSentByte);
}

void ps2_interface_setup(){ //sets up the PS/2 interface
    //LATB7-8 stay low
    _LATB7 = 0;
    _LATB8 = 0;
    
    //TRISB7-8 = 1: PS/2-controlled
    //TRISB7-8 = 0: LOW for sending commands to the PS/2 device
    _TRISB7 = 1;    //CLOCK pin
    _TRISB8 = 1;    //DATA pin
    
    _TRISB5 = 0;    //for debug
    _LATB5 = 1; //for debug
    
    //INT0 interrupt setup (RB7)
    /*
    _INT0IF = 0;    //clear flag
    _INT0EP = 1;    //trigger on negative edge
    _INT0IP = 6;    //second-highest priority
    _INT0IE = 1;    //enable interrupt
    */
    
    //IC1 interrupt setup
    
    //Input capture setup
    __builtin_write_OSCCONL(OSCCON & 0xbf); // unlock PPS
    RPINR7bits.IC1R = 7;                              // set IC1 to RB7
    __builtin_write_OSCCONL(OSCCON | 0x40); // lock   PPS
    
    IC1CON = 0;
    IC1CONbits.ICM = 0b010; //trigger every negative edge
    _IC1IP = 6; //second-highest priority
    
    //TMR 5 setup
    TMR5 = 0;
    T5CONbits.TCKPS = 0;
    PR5 = 3199;    //200us

    T5CONbits.TON = 1;  //timer on, doesn't matter as long as keyboard
    _T5IP = 7;  //highest interrupt priority
    _T5IE = 0;  //don't enable interrupt for now
    _T5IF = 0;
    
    //enable IC1 interrupts
    _IC1IF = 0;
    _IC1IE = 1;
    
    while (read_scan_code() != 0xAA);   //wait for PS/2 self-test to pass
    
    send_scan_code(0xF4);   //command for enable scanning
    
    while (1){
        uint8_t currCode = read_scan_code();
        
        if (currCode == 0xFA)   //if keyboard acknowledges the command
            break;
        
        if (currCode == 0xFE)   //if keyboard requests a resend
            resend_scan_code();
    }
}

void __attribute__((__interrupt__,__auto_psv__)) _IC1Interrupt(void){  //triggers every negative PS/2 Clock edge
    //clearing IC1 
    while(IC1CONbits.ICBNE){
        int i = IC1BUF;
    }
    
    _IC1IF = 0;
    _LATB5 = 0; //for debug
    
    if(sendingByte == 0){   //if not currently sending a byte
        TMR5 = 0;   //reset TMR5 to 0 to reset inter-bit timer
        _T5IF = 0;  //clear TMR5 interrupt flag
        _T5IE = 1;  //ensure TMR5 interrupt is 
        
        if (bitPos < 8){    //during data byte transmission, ordered first because it's the most common
            currByte = currByte | (_RB8 << bitPos++);
            parityCounter += _RB8;
        }
        
        else if (bitPos == 255){    //Start byte (should be LOW)
            currByte = 0;
            if(!_RB8){  //if start bit is actually LOW
                bitPos++;
            }
            else {
                _T5IE = 0;  //stop timer otherwise
            }
        }
        
        else if (bitPos == 8){  //odd parity bit detection
            parityCounter += _RB8;
            if (!(parityCounter & 1)){  //if no odd parity
                _T5IE = 0;
                currByte = 0;
                bitPos = 255;
            }
            else {
                bitPos++;
            }
        }
        
        else { //if bitPos == 9
            _T5IE = 0;
            if (_RB8){  //stop bit successful
                buffer[endPos++] = currByte;
            }
            bitPos = 255;
            parityCounter = 0;
        }
    }
    
    
    else {  //if currently sending a byte
        if (bitPos < 8){    //sending actual byte data
            _TRISB8 = (currByte >> bitPos++) & 1;
            parityCounter += _TRISB8;
        }
        
        else if (bitPos == 8){  //odd parity bit sending
            if (!(parityCounter & 1)){  //if no odd parity yet
                _TRISB8 = 1;
            }
            else {  //if already odd parity
               _TRISB8 = 0;
            }
            bitPos++;
        }
        
        else if (bitPos == 9){   //sending stop bit
            _TRISB8 = 1;    //release clock
            bitPos++;
        }
        
        else {  //there should be an ACK bit from the keyboard
            if (_RB8 == 0){ //ACK bit successful
                sendingByte = 0;
                bitPos = 255;
                parityCounter = 0;
                sendAttempts = 0;
            }
            
            else {  //byte not acknowledged 
                if (++sendAttempts > 3){    //give up!
                    sendAttempts = 0;
                    sendingByte = 0;
                    bitPos = 255;
                    parityCounter = 0;
                    sendAttempts = 0;
                }
                else {
                    send_scan_code(currByte);   //try again!
                }
            }
        }
    }
    
    _LATB5 = 1; //for debug
}

/*
void __attribute__((__interrupt__,__auto_psv__)) _INT0Interrupt(void){  //triggers every negative PS/2 Clock edge
    _INT0IF = 0;
    _LATB5 = 0; //for debug
    
    if(sendingByte == 0){   //if not currently sending a byte
        TMR5 = 0;   //reset TMR5 to 0 to reset inter-bit timer
        _T5IF = 0;  //clear TMR5 interrupt flag
        _T5IE = 1;  //ensure TMR5 interrupt is 
        
        if (bitPos < 8){    //during data byte transmission, ordered first because it's the most common
            currByte = currByte | (_RB8 << bitPos++);
            parityCounter += _RB8;
        }
        
        else if (bitPos == 255){    //Start byte (should be LOW)
            currByte = 0;
            if(!_RB8){  //if start bit is actually LOW
                bitPos++;
            }
            else {
                _T5IE = 0;  //stop timer otherwise
            }
        }
        
        else if (bitPos == 8){  //odd parity bit detection
            parityCounter += _RB8;
            if (!(parityCounter & 1)){  //if no odd parity
                _T5IE = 0;
                currByte = 0;
                bitPos = 255;
            }
            else {
                bitPos++;
            }
        }
        
        else { //if bitPos == 9
            _T5IE = 0;
            if (_RB8){  //stop bit successful
                buffer[endPos++] = currByte;
            }
            bitPos = 255;
            parityCounter = 0;
        }
    }
    
    
    else {  //if currently sending a byte
        if (bitPos < 8){    //sending actual byte data
            _TRISB8 = (currByte >> bitPos++) & 1;
            parityCounter += _TRISB8;
        }
        
        else if (bitPos == 8){  //odd parity bit sending
            if (!(parityCounter & 1)){  //if no odd parity yet
                _TRISB8 = 1;
            }
            else {  //if already odd parity
               _TRISB8 = 0;
            }
            bitPos++;
        }
        
        else if (bitPos == 9){   //sending stop bit
            _TRISB8 = 1;    //release clock
            bitPos++;
        }
        
        else {  //there should be an ACK bit from the keyboard
            if (_RB8 == 0){ //ACK bit successful
                sendingByte = 0;
                bitPos = 255;
                parityCounter = 0;
                sendAttempts = 0;
            }
            
            else {  //byte not acknowledged 
                if (++sendAttempts > 3){    //give up!
                    sendAttempts = 0;
                    sendingByte = 0;
                    bitPos = 255;
                    parityCounter = 0;
                    sendAttempts = 0;
                }
                else {
                    send_scan_code(currByte);   //try again!
                }
            }
        }
    }
    
    _LATB5 = 1; //for debug
}
*/

void __attribute__((__interrupt__,__auto_psv__)) _T5Interrupt(void){
    _IC1IF = 0;
    _IC1IE = 0;
    
    if (sendingByte == 0){  //if not currently sending a byte; triggers if too much time passes between bits, assumes code has failed
        currByte = 0;
        bitPos = 255;
        parityCounter = 0;
    }
    
    
    else {  //if currently sending a byte; this is the START bit
        _TRISB8 = 0;    //pull data low
        TMR5 = 0;
        
        while(TMR5 < 160);    //wait ~10us
        _TRISB7 = 1;    //release clock
        
        bitPos = 0;
        
        //reset IC1 interrupt
        _IC1IF = 0;
        _IC1IE = 1;
    }
}

