/* The panel, on the tilemap: 32 x 24 tiles inside the 40 x 32 of it. Only what changed is
 * written. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "game/data.h"
#include "view/inside.h"

#define P_TEXT  0x30                /* palettes, tools/art/panel.py */
#define P_CLOCK 0x40
#define P_STAFF 0x20
#define P_NOTES 0x80

#define TILES_AT 0x1000             /* in PAGE_PANEL */
#define MAP(r, c) (WRITE + ((uint16_t)((r) + 4) * 40 + (c) + 4) * 2)

static uint8_t shown_score[8], shown_lives, shown_chords, shown_clock[5];
static uint8_t shown_sword, shown_staff, shown_way, wave;

static void cell(uint8_t r, uint8_t c, uint8_t tile, uint8_t look)
{
    uint8_t *p = MAP(r, c);

    p[0] = tile;
    p[1] = look;
}

/* Line y of the screen in a column that has a blade or a staff, with it or without. */
static void blade_line(uint8_t y, uint8_t tiles, uint8_t full)
{
    uint16_t at = ((uint16_t)((y >> 3) + tiles) << 5) + ((y & 7) << 2);

    memcpy(WRITE + TILES_AT + (TILE_BLADE << 5) + at, READ + (full ? FULL_AT : EMPTY_AT) + at, 4);
}

/* The sword gets shorter from its point down: its lines are 33 to 111. */
static void sword(void)
{
    ZXN_WRITE_MMU0(PAGE_BOARD);
    while (shown_sword < game.sword) {
        ++shown_sword;
        blade_line(112 - shown_sword, (uint8_t)-4, 1);
    }
    while (shown_sword > game.sword) {
        blade_line(112 - shown_sword, (uint8_t)-4, 0);
        --shown_sword;
    }
}

/* And the staff of the enemy from its foot up: 73 to 150. */
static void staff(void)
{
    ZXN_WRITE_MMU0(PAGE_BOARD);
    while (shown_staff < game.staff) {
        blade_line(73 + shown_staff, 1, 1);
        ++shown_staff;
    }
    while (shown_staff > game.staff) {
        --shown_staff;
        blade_line(73 + shown_staff, 1, 0);
    }
}

/* A digit of the clock is 2 x 2 characters. 10 and 11 are the dots, on and off, and 12 and 13
 * nothing and the sight. */
static void led(uint8_t n, uint8_t v, uint8_t c)
{
    uint8_t k, t;

    if (shown_clock[n] == v)
        return;
    shown_clock[n] = v;
    for (k = 0; k != 4; ++k) {
        t = ORIG(TABLE_CLOCK + (v << 2) + k);
        if (t != 0xFF)
            cell(20 + (k >> 1), c + (k & 1), TILE_LED + t, P_CLOCK);
    }
}

static void compass(void)
{
    uint8_t n = game.street & 1, k;
    const uint8_t *from;

    if (shown_way == n)
        return;
    shown_way = n;
    ZXN_WRITE_MMU0(PAGE_BOARD);
    for (k = 0; k != 4; ++k) {
        from = READ + (((uint16_t)(1 + (k >> 1)) << 5) + 4 + (k & 1)) * 2;
        cell(1 + (k >> 1), 4 + (k & 1), n ? TILE_ARROW_UP + k : from[0], P_STAFF);
    }
}

/* A colour runs through the notes. */
static void notes(void)
{
    static const uint8_t colours[8] = { 0, 1, 2, 3, 4, 3, 2, 1 };
    uint8_t n;

    wave = (wave + 1) & 7;
    for (n = 0; n != 8; ++n)
        cell(21, 7 + n, TILE_NOTE + (n >= game.chords), P_NOTES + (colours[(n + wave) & 7] << 4));
}

void panel_values(void)
{
    uint8_t n;

    ZXN_WRITE_MMU1(PAGE_PANEL);
    for (n = 0; n != 8; ++n)
        if (shown_score[n] != game.score[n]) {
            shown_score[n] = game.score[n];
            cell(20, 7 + n, TILE_DIGIT + shown_score[n], P_TEXT);
        }
    if (shown_lives != game.lives) {
        shown_lives = game.lives;
        cell(20, 19, TILE_DIGIT + shown_lives, P_TEXT);
    }
    led(0, game.minutes, 24);
    led(1, 10 + (game.colon & 1), 26);
    led(2, game.tens, 27);
    led(3, game.units, 29);
    if (shown_sword != game.sword)
        sword();
    if (shown_staff != game.staff)
        staff();
    compass();
}

void panel_pass(void)
{
    panel_values();
    notes();
}

void panel_start(void)
{
    memset(shown_score, 255, sizeof shown_score);
    memset(shown_clock, 255, sizeof shown_clock);
    shown_lives = 255;
    shown_way = 255;
    shown_sword = FULL_SWORD;       /* the tiles have both */
    shown_staff = FULL_STAFF;
    ZXN_NEXTREG(0x4C, 0x00);        /* colour 0 is black in every palette, and so is what is behind */
    ZXN_NEXTREG(0x1C, 0x08);
    ZXN_NEXTREG(0x1B, 0);
    ZXN_NEXTREG(0x1B, 159);
    ZXN_NEXTREG(0x1B, 0);
    ZXN_NEXTREG(0x1B, 255);
    ZXN_NEXTREG(0x6C, 0);
    ZXN_NEXTREG(0x6E, 0x00);        /* the map at the start of bank 5 */
    ZXN_NEXTREG(0x6F, 0x10);        /* the tiles 4096 bytes after it */
    ZXN_NEXTREG(0x6B, 0x80);        /* 40 x 32, with a byte of attributes */
}
