/* Letters on the playfield. Their shapes are the original's characters, 8 bytes each from
 * 0xDE00 on, and a ramp of 8 colours goes down each of them. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "view/inside.h"

#define LOGO_AT 0x2000              /* after the four faces, in the pages of the faces */

uint8_t letter_line(uint8_t c, uint8_t y)
{
    uint16_t a = 0xDE00 + ((uint16_t)c << 3) + y;

    ZXN_WRITE_MMU0(ORIG_PAGE(a));
    return READ[ORIG_OFS(a)];
}

/* Character c of the set, at x, y of the playfield. Where it has nothing it is black. */
void letter(uint8_t c, uint8_t x, uint8_t y, uint8_t ink)
{
    uint8_t *to, bits, k, n;

    x += LEFT;
    for (n = 0; n != 8; ++n, ++y) {
        bits = letter_line(c, n);
        ZXN_WRITE_MMU1(PAGE_L2 + (y >> 5));
        to = WRITE + ((uint16_t)(y & 31) << 8 | x);
        for (k = 8; k; --k, bits <<= 1)
            *to++ = bits & 0x80 ? ink + n : 0;
    }
}

static uint8_t text_ink(uint8_t row)
{
    if (game.mode != M_TITLE)
        return row < 5 ? RAMP_YELLOW : RAMP_SILVER;
    if (row >= 17)
        return RAMP_PURPLE;
    if (row >= 14)
        return RAMP_GREEN;
    return row == 6 + 2 * control ? RAMP_YELLOW : RAMP_SILVER;
}

/* The character of a map at character row and column c. */
static uint8_t text_at(uint16_t map, uint16_t row, uint8_t c)
{
    uint8_t b = ORIG(0x7400 + ((uint16_t)ORIG(map + (row >> 2)) << 3) + (c >> 2));

    return ORIG(0x6400 + ((uint16_t)b << 4) + ((c & 3) << 2) + ((uint8_t)row & 3));
}

static uint16_t text_map, text_row;

static void line_of_text(uint8_t r)
{
    uint8_t c, k, ink = text_ink(r);

    for (c = 0; c != 24; ++c) {
        k = text_at(text_map, text_row + r, c);
        if (k)
            letter(k, c << 3, r << 3, ink);
    }
}

static void logo(void)
{
    uint8_t y;

    ZXN_WRITE_MMU0(PAGE_FACES + (uint8_t)(LOGO_AT >> 13));
    ZXN_WRITE_MMU1(PAGE_L2);
    for (y = 0; y != 24; ++y)
        memcpy(WRITE + ((uint16_t)y << 8) + LEFT + 64, READ + (LOGO_AT & 0x1FFF) + ((uint16_t)y << 6), 64);
}

void text_all(uint16_t map, uint16_t scroll)
{
    uint8_t r;

    text_map = map;
    text_row = scroll >> 3;
    for (r = game.mode == M_TITLE ? 3 : 0; r != HIGH / 8; ++r)
        line_of_text(r);
    if (game.mode == M_TITLE)
        logo();
}

void text_menu(uint8_t n)
{
    uint8_t r;

    (void)n;
    for (r = 6; r != 14; r += 2)
        line_of_text(r);
}

void text_say(uint16_t at)
{
    uint8_t y = 0, x, c;
    uint16_t from = text_from;

    at -= 0xEEC0;                   /* the buffer has 24 bytes for a line */
    while (at >= 24) {
        at -= 24;
        ++y;
    }
    x = (uint8_t)at << 3;
    while (((c = CITY(from)) & 0x80) == 0) {
        letter(c - 0x40, x, y, RAMP_SILVER);
        x += 8;
        ++from;
    }
}
