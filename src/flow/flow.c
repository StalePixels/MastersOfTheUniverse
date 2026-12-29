/* Bank flow: the loads, once at the start, and then the game.
 *
 * The original's memory comes from the player's file. data/game.bin, at the end of the NEX,
 * has what our pictures change in the original's: each pixel is XORed with 0 or 255 for a
 * clear or a set bit there. So the pictures come to be here, in RAM. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "file/file.h"
#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"
#include "game/data.h"
#include "game/machine.h"
#include "game/pages.h"
#include "view/view.h"
#include "flow/flow.h"

typedef struct {
    uint16_t at;
    uint8_t tile, tiles, wide, high, there;
} figure_t;

typedef struct {
    uint8_t first, count, colours, sets;
} group_t;

#include "game/figures.h"

/* WORKAROUND(z88dk bank-array-integer-range): the plain form is `figures`, which warns. */
static const figure_t *const all = figures;

#define SLOT0 ((uint8_t *)0x0000)
#define SLOT1 ((uint8_t *)0x2000)
#define SLOT2 ((uint8_t *)0x4000)
#define SLOT3 ((uint8_t *)0x6000)

#define SET_CITY 0xE600             /* the original's two sets of characters */
#define SET_TEXT 0xDE00

static uint8_t failed;

/* --- from the card ---------------------------------------------------------*/

/* A part of data/game.bin to pages, through 0x6000. */
static void part(uint32_t at, uint32_t size, uint8_t page, uint16_t ofs)
{
    uint16_t n;

    if (sp_nex_data_seek(at - GAME_BIN))
        failed = 1;
    while (size) {
        n = 0x2000 - ofs;
        if (n > size)
            n = (uint16_t)size;
        ZXN_WRITE_MMU3(page);
        if (sp_nex_data_read(SLOT3 + ofs, n) != n)
            failed = 1;
        ZXN_WRITE_MMU3(11);
        size -= n;
        ofs = 0;
        ++page;
    }
}

static void colours(uint8_t select, const uint8_t *p)
{
    uint8_t n = 0;

    ZXN_WRITE_REG(0x43, select);
    ZXN_WRITE_REG(0x40, 0);
    do {
        ZXN_WRITE_REG(0x44, *p++);
        ZXN_WRITE_REG(0x44, *p++);
    } while (--n);
}

static uint8_t small[2 * KINDS], others[1024];    /* palettes of sprites and panel */

static void files(void)
{
    if (load_group(GROUP_MEMORY) != SPO_OK)
        failed = 1;
    part(AT_PALETTES, sizeof palettes, PAGE_NUMBERS, 0);
    ZXN_WRITE_MMU3(PAGE_NUMBERS);
    memcpy(palettes, SLOT3, sizeof palettes);
    ZXN_WRITE_MMU3(11);
    part(AT_PALETTES + sizeof palettes, sizeof others, PAGE_NUMBERS, 0);
    ZXN_WRITE_MMU3(PAGE_NUMBERS);
    memcpy(others, SLOT3, sizeof others);
    ZXN_WRITE_MMU3(11);
    part(AT_NUMBERS, SIZE_NUMBERS, PAGE_NUMBERS, 0);
    part(AT_BOARD, SIZE_BOARD, PAGE_BOARD, 0);
    part(AT_BLOCKS, SIZE_BLOCKS, PAGE_BLOCKS, 0);
    part(AT_SCENES, SIZE_SCENES, PAGE_SCENES, 0);
    part(AT_FACES, SIZE_FACES, PAGE_FACES, 0);
    part(AT_TILES, SIZE_TILES, PAGE_TILES, 0);
}

/* --- the pictures ----------------------------------------------------------*/

static uint8_t *over_to;
static uint8_t over_bits;

/* The original's 8 pixels over 8 bytes. */
static void over(void) __naked __preserves_regs(d,e,iyl,iyh)
{
/* for (n = 8; n; --n, over_bits <<= 1, ++over_to)
 *     if (over_bits & 0x80)
 *         *over_to = ~*over_to; */
__asm
    ld hl,(_over_to)
    ld a,(_over_bits)
    ld c,a
    ld b,8
over_1:
    rl c
    jr nc,over_2
    ld a,(hl)
    cpl
    ld (hl),a
over_2:
    inc hl
    djnz over_1
    ld (_over_to),hl
    ret
__endasm;
}

/* The original's page 0xC000 is in slot 2 and 0xE000 in slot 0 while pictures are made, and
 * its maps, blocks and rows are at their own addresses in slot 3. */
static const uint8_t *character(uint16_t a)
{
    return a < 0xE000 ? SLOT2 + (a & 0x1FFF) : SLOT0 + (a & 0x1FFF);
}

typedef struct {
    uint16_t a, b;
    uint8_t n, swaps;               /* the swaps of streets that have this change */
} change_t;

/* A street changes some characters for others, 0xD1C9 in the original. */
static const change_t changes[] = {
    { 0xE9B8, 0xEA30, 0x78, 0x82 }, { 0xE650, 0xE6D8, 0x18, 0x4C }, { 0xE668, 0xE780, 0x18, 0x08 },
    { 0xE668, 0xE798, 0x18, 0x10 }, { 0xE668, 0xE7B0, 0x18, 0x20 }, { 0xE608, 0xE690, 0x48, 0x40 },
    { 0xE650, 0xE7B0, 0x18, 0x80 }
};

static uint16_t changed(uint16_t a, uint8_t swap)
{
    const change_t *c;
    uint8_t bit = 1 << swap;

    for (c = changes; c != changes + sizeof changes / sizeof *changes; ++c) {
        if (!(c->swaps & bit))
            continue;
        if (a >= c->a && a < c->a + c->n)
            return a - c->a + c->b;
        if (a >= c->b && a < c->b + c->n)
            return a - c->b + c->a;
    }
    return a;
}

static void blocks(void)
{
    uint8_t k, r, c, y, code, swap;
    const uint8_t *from, *cells;
    uint8_t *to;

    ZXN_WRITE_MMU1(PAGE_NUMBERS);
    memcpy(small, SLOT1 + KINDS_AT, 2 * KINDS);
    for (k = 0; k != KINDS; ++k) {
        ZXN_WRITE_MMU1(PAGE_BLOCKS + (k >> 3));
        cells = &ORIG(0x6400 + ((uint16_t)small[2 * k] << 4));
        swap = small[2 * k + 1];
        for (c = 0; c != 4; ++c)
            for (r = 0; r != 4; ++r) {
                code = *cells++;
                if (!code)
                    continue;
                from = character(changed(SET_CITY + ((uint16_t)code << 3), swap));
                to = SLOT1 + ((uint16_t)(k & 7) << 10) + ((uint16_t)r << 8) + (c << 3);
                for (y = 8; y; --y, to += 32) {
                    over_bits = *from++;
                    if (over_bits) {
                        over_to = to;
                        over();
                    }
                }
            }
    }
}

/* 192 lines or fewer of a full place over what is at a page and an offset. */
static void place(uint16_t map, uint16_t set, uint8_t scroll, uint8_t high, uint8_t first, uint8_t wide, uint8_t page, uint16_t ofs)
{
    uint8_t y, c, l, code;
    const uint8_t *row;

    ZXN_WRITE_MMU1(page);
    for (y = 0; y != high; ++y) {
        l = y + scroll;
        row = &ORIG(0x7400 + ((uint16_t)ORIG(map + (l >> 5)) << 3));
        for (c = first; c != first + wide; ++c) {
            code = ORIG(0x6400 + ((uint16_t)row[c >> 2] << 4) + ((c & 3) << 2) + (l >> 3 & 3));
            if (code) {
                over_bits = *character(set + ((uint16_t)code << 3) + (l & 7));
                over_to = SLOT1 + ofs;
                if (over_bits)
                    over();
            }
            ofs += 8;
            if (ofs == 0x2000) {
                ofs = 0;
                ZXN_WRITE_MMU1(++page);
            }
        }
    }
}

#define SCENE (192U * 152)

static void scenes(void)
{
    static const struct {
        uint16_t map, set;
        uint8_t scroll;
    } of[4] = { { 0x63CE, SET_TEXT, 0 }, { 0x63C4, SET_CITY, 8 }, { 0x63BF, SET_CITY, 0 }, { 0x63C9, SET_TEXT, 0 } };
    uint8_t n;
    uint32_t at = 0;

    for (n = 0; n != 4; ++n, at += SCENE)
        place(of[n].map, of[n].set, of[n].scroll, 152, 0, 24, PAGE_SCENES + (uint8_t)(at >> 13), (uint16_t)at & 0x1FFF);
    place(0x63D8, SET_TEXT, 8, 24, 8, 8, PAGE_FACES + 1, 0);       /* the name in the menu */
}

/* 48 x 40 at 0xE200 and so on, with the open mouth, 16 x 8, after them. */
static void faces(void)
{
    uint8_t n;
    uint16_t k;

    ZXN_WRITE_MMU1(PAGE_FACES);
    over_to = SLOT1;
    for (n = 0; n != 4; ++n)
        for (k = 0; k != 256; ++k) {
            over_bits = SLOT0[0x0200 + ((uint16_t)n << 8) + k];
            over();
        }
}

static uint8_t half(uint8_t bits, uint8_t v)
{
    return bits & 0x80 ? v << 4 : 0;
}

/* The tiles of all that moves: 0 for nothing, 1 for dark and 2 for light, XOR our mask. */
static void tiles(void)
{
    const figure_t *f;
    uint8_t n, k, y, x, there, keep, ink, line, b, v, *to;
    const uint8_t *from;
    uint8_t tile = 0;

    for (n = FIGURES, f = all; n; --n, ++f) {
        k = ORIG_PAGE(f->at);
        ZXN_WRITE_MMU2(k);
        ZXN_WRITE_MMU3(k + 1);
        there = f->there;
        for (k = 0; there; ++k, there >>= 1) {
            if (!(there & 1))
                continue;
            ZXN_WRITE_MMU1(PAGE_TILES + (tile >> 6));
            to = SLOT1 + ((uint16_t)(tile & 63) << 7);
            ++tile;
            for (y = 0; y != 16; ++y) {
                line = (k >> 1 << 4) + y;
                if (line >= f->high)
                    break;
                from = SLOT2 + ORIG_OFS(f->at) + (uint16_t)line * (f->wide << 1);
                for (x = 0; x != 2; ++x) {
                    b = (k & 1) * 2 + x;            /* which byte from the left */
                    if (b >= f->wide) {
                        to += 4;
                        continue;
                    }
                    if (f->wide == 2) {
                        keep = from[1 - b];
                        ink = from[3 - b];
                    } else if (!b) {
                        keep = from[4];
                        ink = from[5];
                    } else {
                        keep = from[2 - b];
                        ink = from[4 - b];
                    }
                    for (b = 4; b; --b) {
                        v = half(ink, 2);
                        if (!v && !(keep & 0x80))
                            v = 0x10;
                        ink <<= 1;
                        keep <<= 1;
                        v |= ink & 0x80 ? 2 : keep & 0x80 ? 0 : 1;
                        ink <<= 1;
                        keep <<= 1;
                        *to++ ^= v;
                    }
                }
            }
        }
    }
}

/* The panel: 32 x 24 cells, 20 tiles without a blade, and then the recipe of each tile: where
 * its bits are, and 32 bytes to XOR with them. */
static void board(void)
{
    uint8_t n, y, r, c, x, bits, *to;
    uint16_t source;
    const uint8_t *from, *cell;

    ZXN_WRITE_MMU1(PAGE_PANEL);
    memset(SLOT1, 0, 40 * 32 * 2);
    ZXN_WRITE_MMU3(PAGE_BOARD);
    for (r = 0; r != 24; ++r)
        memcpy(SLOT1 + ((uint16_t)(r + 4) * 40 + 4) * 2, SLOT3 + ((uint16_t)r << 6), 64);
    from = SLOT3 + EMPTY_AT + 20 * 32;
    for (n = 0; n != BOARD_TILES; ++n) {
        source = *(const uint16_t *)from;
        from += 2;
        to = SLOT1 + 0x1000 + ((uint16_t)n << 5);
        if (n >= 128) {
            ZXN_WRITE_MMU1(PAGE_PANEL + 1);
            to -= 0x2000;
        }
        r = c = 0;
        cell = 0;
        if (source && source < 0x400) {             /* a cell of the loading screen */
            ZXN_WRITE_MMU2(PAGE_ORIG);
            r = (uint8_t)((source - 1) >> 5);
            c = (uint8_t)(source - 1) & 31;
            cell = SLOT2 + ((uint16_t)(r & 0x18) << 8) + ((uint16_t)(r & 7) << 5) + c;
        } else if (source) {
            ZXN_WRITE_MMU2(ORIG_PAGE(source));
            cell = SLOT2 + ORIG_OFS(source);
        }
        for (y = 0; y != 8; ++y) {
            bits = 0;
            if (cell) {
                bits = *cell;
                cell += source < 0x400 ? 256 : 1;
            }
            for (x = 4; x; --x, bits <<= 2)
                *to++ = *from++ ^ ((bits & 0x80 ? 0xF0 : 0) | (bits & 0x40 ? 0x0F : 0));
        }
    }
    ZXN_WRITE_MMU1(PAGE_PANEL);
    memcpy(SLOT3 + FULL_AT, SLOT1 + 0x1000 + (TILE_BLADE << 5), 20 * 32);
}

static void snow(void)
{
    uint16_t n, v = 0x1D2B;

    ZXN_WRITE_MMU1(PAGE_NUMBERS);
    for (n = 0; n != 0x1000; ++n) {
        v ^= v << 7;
        v ^= v >> 9;
        v ^= v << 8;
        SLOT1[SNOW_AT + n] = v & 7;             /* black, and the greys */
    }
}

/* What the rules read from above 0x8000 goes to where the loading screen was. */
static void tables(void)
{
    static const struct {
        uint16_t from, to, n;
    } of[] = {
        { 0xAF8B, TABLE_FIGHT, 0xB27F - 0xAF8B }, { 0xC4D0, TABLE_ANIM, 0xC603 - 0xC4D0 },
        { 0xC44E, TABLE_RUNS, 8 }, { 0xA749, TABLE_BARS, 3 },
        { 0xD290, TABLE_CITY, 0xD943 - 0xD290 }, { 0xA93F, TABLE_WINDOWS, 16 }, { 0xC2D3, TABLE_RINGS, 32 },
        { 0xC7E7, TABLE_SCORES, 64 }, { 0xCD47, TABLE_CLOCK, 56 }, { 0xDBD4, TABLE_TUNE, 300 }
    };
    uint8_t k;

    ZXN_WRITE_MMU2(PAGE_ORIG);
    for (k = 0; k != sizeof of / sizeof *of; ++k) {
        ZXN_WRITE_MMU0(ORIG_PAGE(of[k].from));
        ZXN_WRITE_MMU1(ORIG_PAGE(of[k].from) + 1);
        memcpy((uint8_t *)of[k].to, SLOT0 + ORIG_OFS(of[k].from), of[k].n);
    }
}

void *flow_run(void)
{
    files();
    if (failed) {                               /* there is nothing to go on with */
        ZXN_NEXTREG(0x69, 0x00);
        for (;;)
            z80_outp(0xFE, 2);
    }
    /* The card is not needed again, so the memory of NextZXOS is ours. */
    ZXN_WRITE_MMU0(PAGE_ORIG + 5);
    ZXN_WRITE_MMU2(PAGE_ORIG + 4);
    ZXN_WRITE_MMU3(PAGE_ORIG + 1);
    blocks();
    scenes();
    faces();
    tiles();
    ZXN_NEXTREG(0x69, 0x00);                    /* the loading screen goes */
    colours(0x20, others);
    colours(0x30, others + 512);
    board();
    snow();
    tables();
    ZXN_WRITE_MMU3(PAGE_ORIG + 1);
    machine_on();
    view_do(V_START, 0);
    rules_do();
    return 0;
}
