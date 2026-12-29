/* The screen in a briefing: a face that talks, three bars, and a line of text that moves. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "view/inside.h"

#define FACE_X 72
#define FACE_Y 48
#define FACE_BYTES 2048             /* 48 x 40, then the open mouth, 16 x 8 */
#define TEXT_X 64
#define TEXT_Y 104
#define TEXT_WIDE 96

static uint8_t shown_face, shown_open, shown_bar[3];
static uint16_t snow_at;

static void patch(const uint8_t *from, uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t step)
{
    for (; h; --h, ++y, from += step) {
        ZXN_WRITE_MMU1(PAGE_L2 + (y >> 5));
        memcpy(WRITE + ((uint16_t)(y & 31) << 8) + LEFT + x, from, w);
    }
}

void brief_scene(void)
{
    shown_face = 255;
    shown_open = 0;
    shown_bar[0] = shown_bar[1] = shown_bar[2] = 0;
}

static void bar(uint8_t n)
{
    uint8_t h = brief.bar[n], y, c, line;
    uint8_t *to;

    if (h > 40)
        h = 40;
    if (h == shown_bar[n])
        return;
    shown_bar[n] = h;
    for (line = 40; line; --line) {             /* how high above the foot */
        y = FACE_Y + 40 - line;
        ZXN_WRITE_MMU1(PAGE_L2 + (y >> 5));
        to = WRITE + ((uint16_t)(y & 31) << 8) + LEFT + 128 + (n << 3);
        c = !(line <= h && line & 7) ? 0 : n == 2 ? 88 + 6 : (n ? RAMP_YELLOW : RAMP_GREEN) + 1 + ((uint8_t)(40 - line) >> 3);
        memset(to + 1, c, 6);
    }
}

/* The text is one pixel further to the left. A letter comes in on the right. */
static void text(void)
{
    uint8_t y, bits, ink;
    uint8_t *to;

    ZXN_WRITE_MMU1(PAGE_L2 + (TEXT_Y >> 5));
    for (y = 0; y != 8; ++y) {
        to = WRITE + ((uint16_t)((TEXT_Y & 31) + y) << 8) + LEFT + TEXT_X;
        memcpy(to, to + 1, TEXT_WIDE - 1);
        /* The letter that comes in is the last one, and `step` says how much of it is seen. */
        ink = 0;
        if (brief.step) {
            bits = letter_line(brief.letters[12] - 0x40, y);
            if (bits & 0x80 >> (brief.step - 1))
                ink = RAMP_SILVER + y;
        } else {
            bits = letter_line(brief.letters[11] - 0x40, y);
            if (bits & 1)
                ink = RAMP_SILVER + y;
        }
        to[TEXT_WIDE - 1] = ink;
    }
}

void brief_pass(void)
{
    const uint8_t *face = READ + (uint16_t)brief.face * FACE_BYTES;
    uint8_t n;

    if (brief.noise) {
        snow_at = (snow_at * 5 + 0x3A7) & 0x07FF;
        ZXN_WRITE_MMU0(PAGE_NUMBERS);
        patch(READ + SNOW_AT + snow_at, FACE_X, FACE_Y, 48, 40, 48);
        shown_face = 255;
        if (!brief.bar[0] && !brief.bar[1] && !brief.bar[2])
            for (n = 0; n != 3; ++n)
                bar(n);
        return;
    }
    if (shown_face != brief.face) {
        shown_face = brief.face;
        shown_open = 0;
        ZXN_WRITE_MMU0(PAGE_FACES);
        patch(face, FACE_X, FACE_Y, 48, 40, 48);
    }
    if (shown_open != brief.open) {
        shown_open = brief.open;
        ZXN_WRITE_MMU0(PAGE_FACES);
        if (shown_open)
            patch(face + 1920, FACE_X + 16, FACE_Y + 24, 16, 8, 16);
        else
            patch(face + 24 * 48 + 16, FACE_X + 16, FACE_Y + 24, 16, 8, 48);
    }
    for (n = 0; n != 3; ++n)
        bar(n);
    text();
}
