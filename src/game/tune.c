/* The tune of the menu, on the AY.
 *
 * The original plays it on the speaker: three voices that give short pulses, each after its
 * own number of turns of a loop. A note has two of those numbers, and the third voice has the
 * second number and 1 more, so the two beat. A note can start with a noise. The voices here
 * have the same pitch and time. A second chip gives an echo. */
#include <stdint.h>
#include <intrinsic.h>
#include <string.h>

#include "rules/rules.h"
#include "game/machine.h"

#define TUNE(a) ORIG((a) - 0xDBD4 + TABLE_TUNE)
#define PARTS_AT 0xDBD8             /* for each of 2 parts: offset, notes, times */
#define NOTES_AT 0xDBE0             /* 3 bytes for a note: two numbers, and its noise */

#define TURNS 3500                  /* of the loop in a note */
#define STEP  70000UL               /* T-states in 1/50 s */

uint8_t ay[2][11] = { { 0, 0, 0, 0, 0, 0, 0, 0x3F, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0x3F, 0, 0, 0 } };
volatile uint8_t tune_on;

static uint8_t part, times, left, age;
static uint16_t at;
static uint32_t rest;               /* T-states of the note that are still to come */
static uint16_t tone[3], echo[3];
static uint8_t noise_kind;

static void part_start(void)
{
    uint16_t p = PARTS_AT + 4 * part;

    at = NOTES_AT + (TUNE(p) | (uint16_t)TUNE(p + 1) << 8);
    left = TUNE(p + 2);
}

static void note(void)
{
    uint8_t a = TUNE(at), b = TUNE(at + 1);
    uint32_t t;

    noise_kind = TUNE(at + 2);
    at += 3;
    /* A turn takes 108 T-states, and a pulse 257 or 261 more. */
    t = TURNS * 108UL + 257UL * (TURNS / a + TURNS / b) + 261UL * (TURNS / (b + 1));
    memcpy(echo, tone, sizeof echo);
    /* The AY counts 16 cycles of 1.75 MHz, which is 32 T-states. */
    tone[0] = (uint16_t)(t / TURNS * a >> 5);
    tone[1] = (uint16_t)(t / TURNS * b >> 5);
    tone[2] = (uint16_t)(t / TURNS * (b + 1) >> 5);
    rest += t + (noise_kind ? 51000UL : 0);
    age = 0;
}

static void next(void)
{
    if (left) {
        --left;
        note();
        return;
    }
    if (--times) {
        part_start();
    } else {
        part ^= 1;
        times = TUNE(PARTS_AT + 4 * part + 3);
        part_start();
    }
    --left;
    note();
}

static void voices(uint8_t *r, const uint16_t *t, uint8_t loud)
{
    uint8_t n, v = age < loud ? loud - age : 0;

    if (v < 5 && loud > 9)
        v = 5;
    for (n = 0; n != 3; ++n) {
        *r++ = (uint8_t)t[n];
        *r++ = (uint8_t)(t[n] >> 8);
    }
    r[2] = v;
    r[3] = v > 1 ? v - 1 : v;
    r[4] = v > 1 ? v - 2 : v;
}

void tune_step(void)
{
    if (tune_on == 2) {
        tune_on = 0;
        return;
    }
    while (rest < STEP)
        next();
    rest -= STEP;
    voices(ay[0], tone, 13);
    voices(ay[1], echo, 7);
    ay[0][7] = ay[1][7] = 0x38;
    if (noise_kind && !age) {       /* 15 ms of noise in front of the note */
        ay[0][6] = noise_kind == 1 ? 6 : 20;
        ay[0][7] = 0x1C;
        ay[0][10] = 14;
    }
    ++age;
}

void tune_start(void)
{
    intrinsic_di();
    part = 0;
    times = TUNE(PARTS_AT + 3);
    part_start();
    rest = 0;
    memset(tone, 0, sizeof tone);
    tune_on = 1;
    intrinsic_ei();
}

void tune_stop(void)
{
    uint8_t n;

    intrinsic_di();
    for (n = 8; n != 11; ++n)
        ay[0][n] = ay[1][n] = 0;
    tune_on = 2;                    /* silence, then off */
    intrinsic_ei();
}
