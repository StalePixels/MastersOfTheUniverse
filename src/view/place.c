/* The playfield on Layer 2.
 *
 * A street is a column of blocks. Layer 2 has 192 lines and the playfield shows 152, so line
 * m of the street is at line m modulo 192, and a move paints only the lines that come in. The
 * hardware does the scroll. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "view/inside.h"

static uint16_t from_top, to_top;           /* the line at the top, before and after the pass */
static uint16_t first, last;                /* the lines that Layer 2 has; last is one more */
static uint8_t swap;                        /* of the street's characters */
static uint8_t open;                        /* the curtain, 0 to 76 */
static uint8_t clip_top;                    /* the menu comes from below: nothing over it */
static uint8_t seen_top, seen_bottom;

/* 32 x n bytes, to every 256th from `to` on. */
static const uint8_t *strip_from;
static uint8_t *strip_to;
static uint8_t strip_lines;

static void strip(void) __naked __preserves_regs(iyl,iyh)
{
/* do {
 *     memcpy(strip_to, strip_from, 32);
 *     strip_from += 32;
 *     strip_to += 256;
 * } while (--strip_lines); */
__asm
    ld hl,(_strip_from)
    ld de,(_strip_to)
    ld a,(_strip_lines)
strip_1:
    ld bc,32
    push de
    ldir
    pop de
    inc d
    dec a
    jr nz,strip_1
    ret
__endasm;
}

static void palette(uint8_t ink)
{
    const uint8_t *p = palettes + (ink < 3 || ink > 7 ? 1 : ink - 3) * 512;
    uint8_t n = 0;

    ZXN_NEXTREG(0x43, 0x10);
    ZXN_NEXTREG(0x40, 0);
    do {
        ZXN_WRITE_REG(0x44, *p++);
        ZXN_WRITE_REG(0x44, *p++);
    } while (--n);
}

/* The 6 blocks of a row: page, and offset in it.
 * WORKAROUND(z88dk bank-array-integer-range): the plain form is the arrays alone, which warn. */
static uint8_t page_body[6];
static uint16_t ofs_body[6];
static uint8_t *const page = page_body;
static uint16_t *const ofs = ofs_body;

/* Paints lines m to end - 1 of the street. */
static void lines(uint16_t m, uint16_t end)
{
    uint8_t n, c, y, d, *to_page;
    uint16_t *to_ofs;
    const uint8_t *row;

    while (m < end) {
        /* the numbers of the 6 blocks */
        row = &ORIG(0x7400 + ((uint16_t)ORIG(game.map + (m >> 5)) << 3));
        ZXN_WRITE_MMU0(PAGE_NUMBERS);
        /* WORKAROUND(z88dk ptr-read-array-write): the plain form writes page[c] and ofs[c]. It
         * then reads page[c] in place of the table. */
        to_page = page;
        to_ofs = ofs;
        for (c = 6; c; --c) {
            n = READ[(uint16_t)swap << 8 | *row++];
            *to_page++ = PAGE_BLOCKS + (n >> 3);
            *to_ofs++ = (uint16_t)(n & 7) << 10;
        }
        y = (uint8_t)m & 31;
        d = (uint8_t)(m % TURNING);
        n = 32 - y;                             /* 192 and the pages of Layer 2 are multiples of 32 */
        if (end - m < n)
            n = (uint8_t)(end - m);
        ZXN_WRITE_MMU1(PAGE_L2 + (d >> 5));
        for (c = 0; c != 6; ++c) {
            ZXN_WRITE_MMU0(page[c]);
            strip_from = READ + ofs[c] + ((uint16_t)y << 5);
            strip_to = WRITE + ((uint16_t)y << 8) + LEFT + (c << 5);
            strip_lines = n;
            strip();
        }
        m += n;
    }
}

void place_blank(void)
{
    uint8_t p;

    for (p = 0; p != 6; ++p) {
        ZXN_WRITE_MMU1(PAGE_L2 + p);
        sp_dma_fill(WRITE, 8192, 0);
    }
    from_top = to_top = 0;
    clip_top = 0;
    ZXN_NEXTREG(0x17, 0);
}

/* A full scene: 152 lines of 192. */
static void picture(uint8_t n)
{
    uint32_t at = (uint32_t)n * ((uint16_t)WIDE * HIGH);
    uint8_t y, k;
    uint16_t a;

    for (y = 0; y != HIGH; ++y) {
        a = (uint16_t)at & 0x1FFF;
        k = PAGE_SCENES + (uint8_t)(at >> 13);
        ZXN_WRITE_MMU0(k);
        ZXN_WRITE_MMU1(PAGE_L2 + (y >> 5));
        if (a > 0x2000 - WIDE) {                /* it goes on in the next page */
            memcpy(WRITE + ((uint16_t)(y & 31) << 8) + LEFT, READ + a, 0x2000 - a);
            ZXN_WRITE_MMU0(k + 1);
            memcpy(WRITE + ((uint16_t)(y & 31) << 8) + LEFT + (0x2000 - a), READ, WIDE - (0x2000 - a));
        } else
            memcpy(WRITE + ((uint16_t)(y & 31) << 8) + LEFT, READ + a, WIDE);
        at += WIDE;
    }
}

void place_scene(void)
{
    uint8_t ink = 6;

    place_blank();
    if (game.mode <= M_FLIGHT) {
        swap = CITY(0xD31A + game.street);
        ink = CITY(0xD290 + game.street) & 7;
    }
    palette(ink);
    switch (game.mode) {
    case M_STREET:
    case M_FLIGHT:
        from_top = to_top = first = game.scroll;
        last = first + HIGH;
        lines(first, last);
        break;
    case M_STORE:
        picture(1);
        break;
    case M_FIGHT:
        picture(0);
        break;
    case M_LAST:
        picture(2);
        break;
    case M_BRIEFING:
        picture(3);
        brief_scene();
        break;
    case M_TITLE:
        text_all(game.map, 0xA8);
        from_top = to_top = 0;
        break;
    case M_TEXT:
        text_all(game.map, 0);
        break;
    }
    place_frame(255);
}

void place_pass(void)
{
    uint16_t low, high;

    if (game.mode == M_BRIEFING) {
        brief_pass();
        return;
    }
    if (game.mode > M_FLIGHT && game.mode != M_TITLE)
        return;
    from_top = to_top;
    to_top = game.scroll;
    if (game.mode == M_TITLE)
        return;
    low = from_top < to_top ? from_top : to_top;
    high = (from_top > to_top ? from_top : to_top) + HIGH;
    if (high - low > TURNING || low + TURNING < first || high > last + TURNING) {
        from_top = to_top;                      /* a jump */
        first = to_top;
        last = first + HIGH;
        lines(first, last);
        return;
    }
    if (high > last) {
        lines(last, high);
        last = high;
        if (last - first > TURNING)
            first = last - TURNING;
    }
    if (low < first) {
        lines(low, first);
        first = low;
        if (last - first > TURNING)
            last = first + TURNING;
    }
}

void place_clip(uint8_t top, uint8_t bottom)
{
    seen_top = top;
    seen_bottom = bottom;
    ZXN_NEXTREG(0x1C, 0x03);                    /* both windows, from their first number */
    ZXN_NEXTREG(0x18, LEFT);
    ZXN_NEXTREG(0x18, 255);
    ZXN_WRITE_REG(0x18, top);
    ZXN_WRITE_REG(0x18, bottom);
    ZXN_NEXTREG(0x19, LEFT);
    ZXN_NEXTREG(0x19, 255);
    ZXN_WRITE_REG(0x19, top);
    ZXN_WRITE_REG(0x19, bottom);
}

void curtain_to(uint8_t n)
{
    uint8_t top = 76 - n;

    open = n;
    if (top < clip_top)
        top = clip_top;
    if (n && top < 76 + n)
        place_clip(top, 75 + n);
    else
        place_clip(255, 255);                   /* below the screen: nothing shows */
}

void place_frame(uint8_t n)
{
    uint16_t top;
    int16_t d;

    if (game.mode > M_FLIGHT && game.mode != M_TITLE)
        return;
    d = (int16_t)(to_top - from_top);
    if (n == 255 || !d)
        top = to_top;
    else if (d < 0)
        top = from_top - ((uint16_t)-d * n >> 8);
    else
        top = from_top + ((uint16_t)d * n >> 8);
    if (game.mode == M_TITLE) {
        d = 0xA8 - top;                         /* how far below its place the menu is */
        clip_top = d > 0 ? (uint8_t)d : 0;
        if (clip_top >= HIGH)
            clip_top = 255;
        ZXN_WRITE_REG(0x17, d > 0 ? (uint8_t)(TURNING - d) : (uint8_t)-d);
        curtain_to(open);
        return;
    }
    ZXN_WRITE_REG(0x17, (uint8_t)(top % TURNING));
}

void place_start(void)
{
    open = 0;
    clip_top = 0;
    place_blank();
    place_clip(255, 255);
}
