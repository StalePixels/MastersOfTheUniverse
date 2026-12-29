/* All that moves, on hardware sprites with 4-bit tiles. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "sprite/sprite.h"
#include "view/inside.h"

typedef struct {
    uint16_t at;                    /* its address in the original */
    uint8_t tile, tiles, wide, high, there;
} figure_t;

typedef struct {
    uint8_t first, count, colours, sets;
} group_t;

#include "game/figures.h"

/* Patterns that are not in a group. */
#define P_SHOT  0                   /* of the hero, and 1 for that of an enemy */
#define P_BEAM  2
#define P_CUT   3                   /* one for each of the things 1 to 4 */
#define P_FIRST 7

#define C_FIRE 2                    /* palette for shots and beams */
#define C_RIVAL1 5
#define NOBODY 255

typedef struct {
    uint8_t figure;                 /* NOBODY, or its number */
    uint8_t x0, y0, x, y;           /* before and after the pass */
    uint8_t flip, colours, cut;     /* cut: the line where it goes behind a sill, or 255 */
} seen_t;

typedef struct {
    uint8_t there, x0, y0, x, y, len, len0;
} small_t;

static seen_t seen[THINGS];
static small_t small_body[SHOTS], ray_body[BEAMS];
static uint8_t pattern_body[FIGURES], colours_body[FIGURES];
/* WORKAROUND(z88dk bank-array-integer-range): the plain form is an array alone. z80asm warns
 * "integer range" for an index into an array of a bank, so each has a pointer to it. */
static small_t *const small = small_body, *const ray = ray_body;
static uint8_t *const pattern = pattern_body, *const colours_of = colours_body;
static const figure_t *const all = figures;
static const group_t *const sets = groups;
static uint8_t set_now;             /* the set that is in the sprites' memory */
static uint8_t list[128 * 5], *put;
static uint8_t count, count_was;
static uint8_t tile_buf[128];

/* `count` sprites of 5 bytes from `list`, from sprite 0 on, and then `hide` that are hidden. */
static uint8_t hide;

static void send(void) __naked __preserves_regs(iyl,iyh)
{
/* z80_outp(0x303B, 0);
 * for (n = 0; n != count * 5; ++n)
 *     z80_outp(0x57, list[n]);
 * for (; hide; --hide)
 *     five times z80_outp(0x57, n == 3 ? 0x40 : 0); */
__asm
    ld bc,0x303B
    xor a
    out (c),a
    ld c,0x57
    ld hl,_list
    ld a,(_count)
    or a
    jr z,send_2
send_1:
    outinb
    outinb
    outinb
    outinb
    outinb
    dec a
    jr nz,send_1
send_2:
    ld a,(_hide)
    or a
    ret z
    ld e,0x40
    ld d,0
send_3:
    out (c),d
    out (c),d
    out (c),d
    out (c),e
    out (c),d
    dec a
    jr nz,send_3
    ret
__endasm;
}

static void sprite(uint16_t x, uint8_t y, uint8_t p, uint8_t look)
{
    if (count == 128)
        return;
    x += LEFT + 32;
    *put++ = (uint8_t)x;
    *put++ = y + 32 - 8;            /* the original counts from 8 lines above the playfield */
    *put++ = look | (uint8_t)(x >> 8);
    *put++ = 0xC0 | p >> 1;
    *put++ = p & 1 ? 0xC0 : 0x80;
    ++count;
}

/* --- the sets --------------------------------------------------------------*/

static uint8_t set_wanted(void)
{
    switch (game.mode) {
    case M_FIGHT:
        return game.fight == 2 ? 4 : 2;
    case M_LAST:
        return 8;
    }
    return 1;
}

static void set_load(void)
{
    uint8_t g, n, i, p = P_FIRST, t;
    const group_t *q = sets;

    if (set_now == set_wanted())
        return;
    set_now = set_wanted();
    memset(pattern, 0, sizeof pattern_body);
    for (g = GROUPS; g; --g, ++q) {
        if (!(q->sets & set_now))
            continue;
        i = q->first;
        for (n = q->count; n; --n, ++i) {
            pattern[i] = p;
            colours_of[i] = q->colours << 4;
            for (t = all[i].tile; t != (uint8_t)(all[i].tile + all[i].tiles); ++t, ++p) {
                ZXN_WRITE_MMU0(PAGE_TILES + (t >> 6));
                sp_spr_4bpp_pattern_upload(p, 1, READ + ((uint16_t)(t & 63) << 7));
            }
        }
    }
}

/* --- our own small ones ----------------------------------------------------*/

static const uint8_t shots_look[2][5][5] = {
    { { 0, 9, 8, 9, 0 }, { 9, 8, 15, 8, 9 }, { 8, 15, 15, 15, 8 }, { 9, 8, 15, 8, 9 }, { 0, 9, 8, 9, 0 } },
    { { 0, 6, 5, 6, 0 }, { 6, 3, 2, 3, 6 }, { 5, 2, 15, 2, 5 }, { 6, 3, 2, 3, 6 }, { 0, 6, 5, 6, 0 } }
};
static const uint8_t beam_look[4] = { 9, 15, 8, 10 };

static void dot(uint8_t x, uint8_t y, uint8_t c)
{
    tile_buf[(y << 3) + (x >> 1)] |= x & 1 ? c : c << 4;
}

static void small_make(void)
{
    uint8_t n, x, y;

    for (n = 0; n != 2; ++n) {
        memset(tile_buf, 0, sizeof tile_buf);
        for (y = 0; y != 5; ++y)
            for (x = 0; x != 5; ++x)
                dot(x, y, shots_look[n][y][x]);
        sp_spr_4bpp_pattern_upload(P_SHOT + n, 1, tile_buf);
    }
    memset(tile_buf, 0, sizeof tile_buf);
    for (y = 0; y != 16; ++y)
        for (x = 0; x != 4; ++x)
            dot(x, y, beam_look[x]);
    sp_spr_4bpp_pattern_upload(P_BEAM, 1, tile_buf);
}

/* --- the start -------------------------------------------------------------*/

void things_start(void)
{
    ZXN_NEXTREG(0x15, 0x41);        /* sprites on, number 0 on top, over Layer 2 */
    ZXN_NEXTREG(0x4B, 0x00);        /* 0 is transparent */
    small_make();
    set_now = 0;
    count_was = 128;
    things_clear();
}

void things_clear(void)
{
    uint8_t n;

    for (n = 0; n != THINGS; ++n)
        seen[n].figure = NOBODY;
    for (n = 0; n != SHOTS; ++n)
        small[n].there = 0;
    for (n = 0; n != BEAMS; ++n)
        ray[n].there = 0;
    count = 0;
    hide = count_was;
    send();
    count_was = 0;
}

static uint8_t figure_of(uint16_t at)
{
    uint8_t n;

    for (n = 0; n != FIGURES; ++n)
        if (all[n].at == at)
            return pattern[n] ? n : NOBODY;
    return NOBODY;
}

/* Where it was: at its old place, when that is near. */
static uint8_t near(uint8_t a, uint8_t b)
{
    return (uint8_t)(a - b + 24) < 49;
}

static void thing_take(uint8_t n)
{
    const thing_t *t = things + n;
    seen_t *s = seen + n;
    uint8_t f = t->kind ? figure_of(t->pic) : NOBODY;

    if (f != NOBODY) {
        if (s->figure != NOBODY && near(s->x, t->x) && near(s->y, t->y)) {
            s->x0 = s->x;
            s->y0 = s->y;
        } else {
            s->x0 = t->x;
            s->y0 = t->y;
        }
        s->x = t->x;
        s->y = t->y;
        s->flip = t->flip ? 8 : 0;
        s->cut = t->type == T_SHOOTER ? t->y + t->h : 255;
        s->colours = colours_of[f];
        /* The second rival has the legs of the first one, in his own colours. */
        if (set_now == 4 && s->colours == C_RIVAL1 << 4)
            s->colours += 16;
    }
    s->figure = f;
}

void things_pass(void)
{
    uint8_t n, x, y;
    const shot_t *s = shots;
    const beam_t *b = beams_seen;

    if (game.mode > M_LAST)         /* the rules keep their things there, but nobody is seen */
        return;
    set_load();
    for (n = 0; n != THINGS; ++n)
        thing_take(n);
    for (n = 0; n != SHOTS; ++n, ++s) {
        small_t *p = small + n;

        if (game.mode > M_STORE || !s->owner) {
            p->there = 0;
            continue;
        }
        x = (uint8_t)(s->x >> 8);
        y = (uint8_t)(s->y >> 8);
        if (p->there == s->owner && near(p->x, x) && near(p->y, y)) {
            p->x0 = p->x;
            p->y0 = p->y;
        } else {
            p->x0 = x;
            p->y0 = y;
        }
        p->x = x;
        p->y = y;
        p->there = s->owner;
    }
    for (n = 0; n != BEAMS; ++n, ++b) {
        small_t *p = ray + n;

        if (!b->on || game.mode != M_FLIGHT) {
            p->there = 0;
            continue;
        }
        if (p->there && near(p->y, b->y)) {
            p->y0 = p->y;
            p->len0 = p->len;
        } else {
            p->y0 = b->y;
            p->len0 = b->len;
        }
        p->x = b->x;
        p->y = b->y;
        p->len = b->len;
        p->there = 1;
    }
}

void things_scene(void)
{
    set_load();
    ZXN_NEXTREG(0x15, 0x41);
    if (game.mode > M_LAST)
        return;
    things_pass();
    things_frame(255);
}

/* The first `lines` lines of a tile, for one who is behind a sill. */
static void cut_send(uint8_t n, uint8_t tile, uint8_t lines)
{
    static uint8_t was[8];                      /* tile and lines of each */
    uint8_t *w = was;

    w += n << 1;
    if (w[0] == tile && w[1] == lines)
        return;
    w[0] = tile;
    w[1] = lines;
    memset(tile_buf, 0, sizeof tile_buf);
    ZXN_WRITE_MMU0(PAGE_TILES + (tile >> 6));
    if (lines)
        memcpy(tile_buf, READ + ((uint16_t)(tile & 63) << 7), (uint16_t)lines << 3);
    sp_spr_4bpp_pattern_upload(P_CUT + n, 1, tile_buf);
}

void things_frame(uint8_t n)
{
    uint8_t i, k, x, y, p, there, len;
    const seen_t *s;
    const small_t *m;
    const figure_t *f;

    put = list;
    count = 0;
    for (m = small; m != small + SHOTS; ++m)
        if (m->there)
            sprite(between(m->x0, m->x, n), between(m->y0, m->y, n), P_SHOT + (m->there == 1), C_FIRE << 4);
    for (m = ray; m != ray + BEAMS; ++m) {
        if (!m->there)
            continue;
        y = between(m->y0, m->y, n);
        len = between(m->len0, m->len, n);
        if (y || len > 16)
            sprite(m->x, y, P_BEAM, C_FIRE << 4);
        if (len > 16 || !y)
            sprite(m->x, y + len - 16, P_BEAM, C_FIRE << 4);
    }
    for (i = THINGS; i;) {
        --i;
        s = seen + i;
        if (s->figure == NOBODY)
            continue;
        f = all + s->figure;
        x = between(s->x0, s->x, n);
        y = between(s->y0, s->y, n);
        p = pattern[s->figure];
        if (s->cut != 255) {
            len = s->cut - y;
            cut_send(i - 1, f->tile, len > 16 ? 16 : len);
            sprite(x, y, P_CUT + i - 1, s->colours);
            continue;
        }
        there = f->there;
        for (k = 0; there; ++k, there >>= 1)
            if (there & 1)
                sprite(x + ((k & 1) << 4), y + (k >> 1 << 4), p++, s->colours | s->flip);
    }
    hide = count_was > count ? count_was - count : 0;
    send();
    count_was = count;
}
