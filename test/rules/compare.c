/* Runs the original's own code in a small Z80 beside the rules of src/rules, with the same
 * keys, and compares the state after each pass.
 *
 *   compare MEMORY SEED PASSES [CASE]
 *
 * MEMORY has the 64K of the original as its loader leaves it. CASE is where the game starts:
 * 0 the first street, 1 the scrapyard, 2 the store, 3 the flight, 4 the last fight, 5 a street
 * that the seed gives, at a time that it gives. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include "z80.h"
#include "../../src/rules/rules.h"

uint8_t orig[65536];
static uint32_t seed;
static uint32_t dice(uint32_t n) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed % n; }
static uint8_t held, enter, digit = 255;
static long passes, limit;
static int where_from, started, streets[46], modes[8], events[8];

static u8 read_r(void) { return 0; }
static u8 port_in(u16 p)
{
    u8 v = 0;

    switch (p >> 8) {
    case 0x7F: v = held & K_FIRE ? 1 : 0; break;
    case 0xFE: v = (held & K_LEFT ? 2 : 0) | (held & K_RIGHT ? 4 : 0); break;
    case 0xDF: v = held & K_UP ? 2 : 0; break;
    case 0xBF: v = (held & K_DOWN ? 4 : 0) | enter; break;
    case 0x00: v = 1; break;
    case 0xF7: v = digit == 1 ? 1 : digit == 2 ? 2 : 0; break;
    case 0xEF: v = digit == 0 ? 1 : 0; break;
    }
    return ~v;
}

static u16 o16(u16 a) { return M[a] | M[a + 1] << 8; }

static int bad;
static void same(const char *name, int n, long a, long b)
{
    if (a != b && bad < 20) {
        printf("pass %ld: %s %d is %lx, the original has %lx\n", passes, name, n, b, a);
        ++bad;
    }
}

static void compare(void)
{
    int n, k;

    same("scroll", 0, o16(0xC5FB), game.scroll);
    same("speed", 0, o16(0xC5FF), game.speed);
    same("seed", 0, o16(0xA2B4), rnd_seed);
    same("count", 0, o16(0xA2B6) | (long)o16(0xA2B8) << 16, rnd_count);
    same("chords", 0, M[0xC7AD], game.chords);
    if (!started)
        return;
    for (n = 0; n < THINGS; ++n) {
        u16 a = 0xB864 + 16 * n;
        const thing_t *t = things + n;

        same("x of", n, M[a], t->x);
        same("y of", n, M[a + 1], t->y);
        same("kind of", n, M[a + 2], t->kind);
        same("height of", n, M[a + 3], t->h);
        same("picture of", n, o16(a + 4), t->pic);
        same("flip of", n, M[a + 6], t->flip);
        same("type of", n, M[a + 7], t->type);
        for (k = 0; k < 8; ++k)
            same("parameter of", 10 * n + k, M[a + 8 + k], t->p[k]);
    }
    for (n = 0; n < SHOTS; ++n) {
        u16 a = 0xC0D7 + 9 * n;

        same("owner of shot", n, M[a], shots[n].owner);
        same("x of shot", n, o16(a + 1), shots[n].x);
        same("y of shot", n, o16(a + 3), shots[n].y);
        same("dx of shot", n, o16(a + 5), shots[n].dx);
        same("dy of shot", n, o16(a + 7), shots[n].dy);
    }
    for (n = 0; n < BEAMS; ++n) {
        u16 a = 0xBF94 + 5 * n;

        same("beam", n, M[a], beams[n].on);
        if (M[a]) {
            same("x of beam", n, M[a + 1], beams[n].x);
            same("y of beam", n, M[a + 2], beams[n].y);
            same("length of beam", n, M[a + 3], beams[n].len);
            same("speed of beam", n, M[a + 4], beams[n].dy);
        }
    }
    for (n = 0; n < 8; ++n)
        same("digit", n, M[0xC7E7 + n], game.score[n]);
    same("minutes", 0, M[0xCCE4], game.minutes);
    same("tens", 0, M[0xCCE6], game.tens);
    same("units", 0, M[0xCCE7], game.units);
    same("tick", 0, M[0xCC62], game.tick);
    same("lives", 0, M[0xA4C8], game.lives);
    same("sword", 0, M[0xC604], game.sword);
    same("staff", 0, M[0xC620], game.staff);
    same("street", 0, M[0xD1C8], game.street);
    same("stage", 0, M[0xA4C9], game.stage);
    same("stun", 0, M[0xBDD0], game.stun);
    same("face", 0, M[0xB8D8], game.face);
    same("want", 0, M[0xB8D9], game.want);
    same("drift", 0, M[0xB8D4], game.drift);
    same("fired", 0, M[0xC073], game.fired);
    same("map", 0, o16(0xC5FD), game.map);
}

static void finish(void)
{
    int n, s = 0;

    for (n = 0; n < 46; ++n)
        s += streets[n] != 0;
    printf("%s: case %d seed ok, %ld passes, %d streets, street %d flight %d store %d fight %d last %d briefing %d text %d, over %d times\n",
           bad ? "BAD" : "equal", where_from, passes, s, modes[0], modes[1], modes[2], modes[3], modes[4], modes[5], modes[7], events[0]);
    exit(bad != 0);
}

static void both(u16 a, u8 v) { M[a] = v; }

static void clock_at(uint8_t m, uint8_t t)
{
    both(0xCCE4, game.minutes = m);
    both(0xCCE6, game.tens = t);
    both(0xCCE7, game.units = 5);
}

static void go(uint8_t street, uint16_t scroll)
{
    uint16_t map = o16(0xD348 + 2 * street);

    both(0xD1C8, game.street = street);
    game.map = map; M[0xC5FD] = map; M[0xC5FE] = map >> 8;
    game.scroll = scroll; M[0xC5FB] = scroll; M[0xC5FC] = scroll >> 8;
}

static void start_case(void)
{
    switch (where_from) {
    case 1: both(0xA4C9, game.stage = 1); clock_at(8, 2); go(0x20, 0x10); break;
    case 2: both(0xA4C9, game.stage = 2); clock_at(6, 2); go(0x23, 0x10); break;
    case 3: case 4: both(0xA4C9, game.stage = 3); clock_at(4, 2); go(0x29, 0x10); break;
    case 5:
        both(0xA4C9, game.stage = dice(4));
        clock_at(1 + dice(8), dice(6));
        go(dice(46) % 43, 0x1E + 0xA0 * dice(3));
        break;
    }
}

void pass_show(void)
{
    long steps = 0;

    while (Z.pc != 0xCC16) {
        step1();
        if (++steps > 80000000L) {
            printf("the original does not come to an end of pass %ld, pc %04x\n", passes, Z.pc);
            exit(1);
        }
    }
    ++passes;
    compare();
    if (bad || passes >= limit)
        finish();
    ++modes[game.mode];
    digit = 255;
    if (game.mode == M_STREET && !started) {
        started = 1;
        start_case();
    }
    if (started && game.mode == M_STREET)
        ++streets[game.street];
    if (started && game.mode < M_BRIEFING) {
        if (where_from == 4 && game.flight && game.flight_left > 3) {
            game.flight_left = 3; M[0xA96F] = 3; M[0xA970] = 0;
            both(0xC7AD, game.chords = 6);
        }
        if ((where_from == 4 || where_from == 3) && game.sword < 20)
            both(0xC604, game.sword = 60);
    }
    if (!dice(7)) {
        static const uint8_t ways[] = { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_UP, K_DOWN, K_UP | K_LEFT, K_UP | K_RIGHT, K_DOWN | K_LEFT, K_DOWN | K_RIGHT, 0, 0 };
        held = ways[dice(12)];
        if (game.mode == M_STREET && dice(3))
            held = game.scroll < 0x200 ? K_DOWN : K_UP;
        if (game.mode == M_LAST)
            held = dice(3) ? K_RIGHT : K_UP;
    }
    if (game.mode == M_STORE && dice(8)) {      /* the sight goes to somebody */
        int n;

        for (n = 1; n < 5 && !(things[n].type == T_SHOOTER || things[n].type == T_RUNNER); ++n)
            ;
        if (n < 5) {
            int dx = things[n].x - things[0].x, dy = things[n].y - things[0].y;
            held = dx > 4 ? K_RIGHT : dx < -4 ? K_LEFT : dy > 4 ? K_DOWN : dy < -4 ? K_UP : 0;
        }
    }
    if (game.mode == M_FIGHT && dice(3))        /* he goes to the other one, and strikes */
        held = things[3].x > things[0].x + 26 ? K_RIGHT : dice(2) ? K_UP : 0;
    if (where_from == 5 && started && game.mode == M_STREET && !dice(150))
        go(dice(46) % 43, 0x1E + 0xA0 * dice(3));
    held &= ~K_FIRE;
    if (dice(2))
        held |= K_FIRE;
    if (game.mode == M_LAST && dice(4))
        held &= ~K_FIRE;
    enter = !dice(60);
    keys = held;
    Z.pc = 0xC6D4;                  /* past the copy to the screen */
    while (Z.pc != 0xC6D7)          /* it reads the keys */
        step1();
}

void sound(uint8_t n) { (void)n; }
void curtain(uint8_t opens) { (void)opens; }
void scene(void) { }
void say(uint16_t text, uint16_t at) { (void)text; (void)at; }
void pause_for(uint8_t steps) { (void)steps; }
uint8_t key_enter(void) { return enter; }
uint8_t key_any(void) { return 1; }
void title_wait(void) { digit = 0; if (started) ++events[0]; started = 0; }
uint8_t key_digit(void) { if (digit == 255) digit = where_from == 4 ? 1 : 1 + dice(2); return digit; }

int main(int argc, char **argv)
{
    static const u16 waits[] = { 0xA317, 0xA35B, 0xA389, 0xA3BA, 0xA3F1, 0xA42E };
    static const u16 stubs[] = { 0xC8D7, 0xC915, 0xD965, 0xCC22, 0xB59E, 0xC957, 0xCA65, 0xDB01, 0xC696 };
    unsigned n;
    FILE *f = fopen(argv[1], "rb");

    if (argc < 4 || !f || fread(M, 1, 65536, f) != 65536)
        return 2;
    memcpy(orig, M, 65536);
    seed = atoi(argv[2]) * 2654435761u + 1;
    limit = atol(argv[3]);
    where_from = argc > 4 ? atoi(argv[4]) : 0;
    for (n = 0; n < sizeof waits / sizeof *waits; ++n)
        M[waits[n]] = 1, M[waits[n] + 1] = 0;
    for (n = 0; n < sizeof stubs / sizeof *stubs; ++n)
        M[stubs[n]] = 0xC9;
    M[0xA24D] = 1;
    M[0xA24F] = 1;
    M[0xCBBC] = 0xC3; M[0xCBBD] = 0x11; M[0xCBBE] = 0xCC;
    M[0xD617] = 0;
    Z.pc = 0xA100;
    rules_forever();
    return 0;
}
