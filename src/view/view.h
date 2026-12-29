/* Bank view: what the player sees. It reads the state and never changes it. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>

/* For view_do, with a number:
 *   V_START    the hardware, once
 *   V_SCENE    a new place, behind the curtain
 *   V_PASS     takes the state after a pass
 *   V_FRAME    a picture, n / 256 of the way from the last pass to this one; 255 is there
 *   V_CURTAIN  n lines are open on each side of the middle, 0 to 76
 *   V_BLANK    an empty playfield
 *   V_SAY      the text at text_from, at place n of the original's buffer
 *   V_MENU     control n is the chosen one */
enum { V_START, V_SCENE, V_PASS, V_FRAME, V_CURTAIN, V_BLANK, V_SAY, V_MENU };

extern uint16_t text_from;

#endif
