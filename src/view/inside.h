/* Shared by the files of bank view. */
#ifndef INSIDE_H
#define INSIDE_H

#include <stdint.h>
#include <arch/zxn.h>
#include "rules/rules.h"
#include "game/machine.h"
#include "game/pages.h"
#include "view/view.h"

/* The playfield on Layer 2. */
#define LEFT  64
#define WIDE  192
#define HIGH  152
#define TURNING 192                 /* lines of Layer 2: the picture turns round in them */

#define READ  ((const uint8_t *)0x0000)     /* the page in slot 0 */
#define WRITE ((uint8_t *)0x2000)           /* the page in slot 1 */

#define RAMP_SILVER 104              /* ramps for letters, tools/art/scenes.py */
#define RAMP_YELLOW 112
#define RAMP_GREEN  120
#define RAMP_PURPLE 128
#define RAMP_BRIGHT 136
#define RAMP_GREY   1

/* from + n / 256 of the way to `to`; all of it when n is 255 */
uint8_t between(uint8_t from, uint8_t to, uint8_t n);

/* place.c */
void place_start(void);
void place_scene(void);
void place_pass(void);
void place_frame(uint8_t n);
void place_blank(void);
void place_clip(uint8_t top, uint8_t bottom);   /* the lines that show */
void curtain_to(uint8_t n);

/* text.c */
void text_all(uint16_t map, uint16_t scroll);
void text_say(uint16_t at);
void text_menu(uint8_t n);
void letter(uint8_t c, uint8_t x, uint8_t y, uint8_t ink);
uint8_t letter_line(uint8_t c, uint8_t y);

/* brief.c */
void brief_scene(void);
void brief_pass(void);

/* things.c */
void things_start(void);
void things_scene(void);
void things_pass(void);
void things_frame(uint8_t n);
void things_clear(void);

/* panel.c */
void panel_start(void);
void panel_values(void);            /* what changed */
void panel_pass(void);              /* that, and the colours of the notes */

#endif
