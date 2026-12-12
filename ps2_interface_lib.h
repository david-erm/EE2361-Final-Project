/* 
 * File: ps2_interface_lib.h
 * Author: raleigh
 * Comments:
 * Revision history: 
 */

// This is a guard condition so that contents of this file are not included
// more than once.  
#ifndef PS2_INTERFACE_LIB_H
#define	PS2_INTERFACE_LIB_H

#include <xc.h> // include processor files - each processor file is guarded.  
#include <stdint.h>
#include <stdbool.h>
void ps2_interface_setup(void);
static void ps2_reset_frame(void);
uint8_t read_scan_code(void);
static bool ps2_wait_clk(uint8_t level);
bool ps2_send_byte(uint8_t data);
uint8_t read_scan_code(void);

void send_scan_code(uint8_t outputByte);

#endif	/* PS2_INTERFACE_LIB_H */

