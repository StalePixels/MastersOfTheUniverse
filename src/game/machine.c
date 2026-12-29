#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "rules/rules.h"
#include "game/machine.h"
#include "game/pages.h"
#include "view/view.h"

volatile uint16_t ticks;
volatile uint8_t frames;
volatile uint16_t passes, pictures, late;
static uint8_t frame_ticks;
uint8_t palettes[5 * 512];

/* --- the interrupts --------------------------------------------------------*/

static uint8_t vectors[63];         /* 32 of them, on a multiple of 32 */
void wait_isr(void);
extern uint8_t wait_room[767], wait_page;       /* sound.asm */
extern volatile uint8_t wait_in, wait_out, wait_busy;
void wait_start(void);

static uint8_t tune_ticks;

static void ay_write(void)
{
    uint8_t n, c;

    for (c = 0; c != 2; ++c) {
        z80_outp(0xFFFD, c ? 0xFE : 0xFF);      /* a chip, both sides */
        for (n = 0; n != 11; ++n) {
            z80_outp(0xFFFD, n);
            z80_outp(0xBFFD, ay[c][n]);
        }
    }
}

static void frame(void)
{
    intrinsic_ei();                 /* the speaker does not wait for a tune */
    ++frames;
    ticks += frame_ticks;
    if (!tune_on)
        return;
    tune_ticks += frame_ticks;
    if (tune_ticks < 6)
        return;
    tune_ticks -= 6;
    tune_step();
    ay_write();
}

void machine_on(void)
{
    uint8_t *v = (uint8_t *)(((uint16_t)vectors + 31) & 0xFFE0);

    wait_page = (uint8_t)(((uint16_t)wait_room + 255) >> 8);
    frame_ticks = 6;
    ZXN_WRITE_REG(0x08, ZXN_READ_REG(0x08) | 0x12);     /* three AY chips, and the speaker */
    ay_write();
    sp_irq_im2_on(v, frame);
    intrinsic_di();
    *(uint16_t *)(v + 6) = (uint16_t)wait_isr;  /* CTC channel 0 */
    if (sp_video_is_60hz())
        frame_ticks = 5;
    intrinsic_ei();
}

void frame_wait(void)
{
    uint8_t n = frames;

    while (n == frames)
        ;
}

uint16_t ticks_now(void)
{
    uint16_t t;

    do
        t = ticks;
    while (t != ticks);
    return t;
}

/* --- the speaker -----------------------------------------------------------
 *
 * A sound of the original is a row of waves. Its speaker is off and then on for a time that a
 * number gives, and the number changes from wave to wave in one of three ways. The numbers are
 * in the original's code from 0xD919 on, 6 bytes for a sound: how many waves, the first
 * number, and a jump to the way. The original waits for its sounds. Here an interrupt changes
 * the speaker (sound.asm), and the game goes on. A unit of time is 2 T-states of 3.5 MHz. */

#define SOUND_AT 0xD919

static void wait_add(uint16_t t)
{
    uint8_t *p = (uint8_t *)((uint16_t)wait_page << 8 | wait_in);

    p[0] = (uint8_t)t;
    p[256] = (uint8_t)(t >> 8);
    ++wait_in;
}

void sound(uint8_t n)
{
    uint16_t at = SOUND_AT + 6 * n, t;
    uint8_t waves = CITY(at + 1), d = CITY(at + 3);
    uint8_t way = (uint8_t)at + 6 + CITY(at + 5);       /* where the jump goes */

    if ((uint8_t)(wait_out - wait_in - 1) < (uint8_t)(waves << 1) && wait_busy)
        return;                     /* no room: too many sounds at once */
    do {
        t = (uint16_t)(d ? d : 256) * 13;
        wait_add((t + 17) >> 1);
        wait_add((t + 61) >> 1);
        if (way == 0x4A)
            --d;
        else if (way == 0x52)
            ++d;
        else
            d = d << 2 | d >> 6;
    } while (--waves);
    if (!wait_busy)
        wait_start();
}

/* --- the keys --------------------------------------------------------------*/

#define KEYS(row) ((uint8_t)~z80_inp((uint16_t)(row) << 8 | 0xFE))

static uint8_t keys_read(void)
{
    uint8_t r = 0, k;

    k = KEYS(0xEF);                 /* 0 9 8 7 6 from bit 0 on */
    switch (control) {
    case 1:
        return z80_inp(0x1F) & 0x1F;
    case 2:                         /* 5 6 7 8, and 0 */
        if (k & 1)
            r = K_FIRE;
        if (k & 4)
            r |= K_RIGHT;
        else if (KEYS(0xF7) & 0x10)
            r |= K_LEFT;
        if (k & 8)
            r |= K_UP;
        else if (k & 0x10)
            r |= K_DOWN;
        return r;
    case 3:                         /* 6 7 8 9, and 0 */
        if (k & 1)
            r = K_FIRE;
        if (k & 0x10)
            r |= K_LEFT;
        if (k & 8)
            r |= K_RIGHT;
        if (k & 2)
            r |= K_UP;
        if (k & 4)
            r |= K_DOWN;
        return r;
    }
    if (k & 1 || KEYS(0x7F) & 1)    /* Z X O K, and SPACE or 0 */
        r = K_FIRE;
    k = KEYS(0xFE);
    if (k & 2)
        r |= K_LEFT;
    else if (k & 4)
        r |= K_RIGHT;
    if (KEYS(0xDF) & 2)
        r |= K_UP;
    else if (KEYS(0xBF) & 4)
        r |= K_DOWN;
    return r;
}

uint8_t key_any(void)
{
    return KEYS(0x00) & 0x1F || (control == 1 && z80_inp(0x1F) & K_FIRE);
}

uint8_t key_enter(void)
{
    return KEYS(0xBF) & 1;
}

uint8_t key_digit(void)
{
    uint8_t k, n;

    if (KEYS(0xEF) & 1)
        return 0;
    k = KEYS(0xF7) & 0x0F;
    for (n = 1; k; ++n, k >>= 1)
        if (k & 1)
            return n;
    return 255;
}

static uint8_t key_h(void)
{
    return KEYS(0xBF) & 0x10;
}

/* Q ends the game, and H holds it until H is pressed again. */
static void key_stops(void)
{
    if (KEYS(0xFB) & 1)
        leaving = L_QUIT;
    if (!key_h())
        return;
    while (key_h())
        ;
    while (!key_h())
        ;
    while (key_h())
        ;
}

/* --- the time of a pass ----------------------------------------------------
 *
 * How long the original takes for a pass in each part of the game, in 1/300 s: M_STREET,
 * M_FLIGHT, M_STORE, M_FIGHT, M_LAST, M_BRIEFING, M_TITLE, M_TEXT. */
static const uint8_t lengths[8] = { 26, 28, 26, 25, 23, 8, 19, 6 };

static uint16_t pass_start;
static uint8_t seen;                /* fire was down at some moment of the pass */

/* The picture goes from the last pass to this one while the time of the pass runs. */
void pass_show(void)
{
    uint8_t length = lengths[game.mode], n, was;
    uint16_t t;

    view_do(V_PASS, 0);
    if (ticks_now() - pass_start > 60)
        pass_start = ticks_now();   /* there was a break */
    seen = 0;
    was = frames;
    do {
        while (was == frames)
            ;
        if ((uint8_t)(frames - was) > 1)
            ++late;
        was = frames;
        t = ticks_now() - pass_start;
        n = t >= length ? 255 : (uint8_t)((uint16_t)(t << 8) / length);
        view_do(V_FRAME, n);
        ++pictures;
        keys = keys_read();
        seen |= keys & K_FIRE;
    } while (t < length);
    pass_start += length;
    keys |= seen;
    ++passes;
    key_stops();
}

void pause_for(uint8_t steps)
{
    uint16_t t = ticks_now();
    uint16_t n = (uint16_t)steps * 6;

    while (ticks_now() - t < n)
        ;
    key_stops();
}

#define CURTAIN 88                  /* 1/300 s: what the original takes */

/* 0 closes, 1 opens, 2 opens at once. */
void curtain(uint8_t opens)
{
    uint16_t t = ticks_now(), d;

    if (opens != 2) {
        do {
            frame_wait();
            d = ticks_now() - t;
            if (d > CURTAIN)
                d = CURTAIN;
            view_do(V_CURTAIN, (opens ? d : CURTAIN - d) * 76 / CURTAIN);
        } while (d != CURTAIN);
    } else
        view_do(V_CURTAIN, 76);
    if (!opens)
        view_do(V_BLANK, 0);
}

void scene(void)
{
    view_do(V_SCENE, 0);
}

void say(uint16_t text, uint16_t at)
{
    text_from = text;
    view_do(V_SAY, at);
}

void title_wait(void)
{
    view_do(V_MENU, control);
    if (!tune_on)
        tune_start();
    while (key_any())
        frame_wait();
    while (key_digit() > 4)
        frame_wait();
    if (!key_digit())
        tune_stop();
}
