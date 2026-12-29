/* Main memory: time, sound, keys. */
#ifndef MACHINE_H
#define MACHINE_H

#include <stdint.h>
#include "spooge.h"

/* --- time: 1/300 s, so a frame is 6 at 50 Hz and 5 at 60 Hz ----------------*/
extern volatile uint16_t ticks;
extern volatile uint8_t frames;
void machine_on(void);
void frame_wait(void);              /* until the next interrupt */
uint16_t ticks_now(void);

/* --- the tune of the menu --------------------------------------------------*/
void tune_start(void);
void tune_stop(void);
void tune_step(void);               /* once each 1/50 s, from the interrupt */
extern uint8_t ay[2][11];           /* registers of two chips */
extern volatile uint8_t tune_on;

/* --- the ways to the banks -------------------------------------------------*/
void view_do(uint8_t what, uint16_t n);
void rules_do(void);
extern uint8_t palettes[5 * 512];   /* Layer 2, for the ink 3 to 7 of a street */

/* For the tests: passes of the rules, pictures, and pictures that came late. */
extern volatile uint16_t passes, pictures, late;

#endif
