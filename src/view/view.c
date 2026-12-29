/* The way into bank view, and the hardware. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "view/inside.h"

typedef struct {
    uint8_t what;
    uint16_t n;
} view_request_t;

uint8_t between(uint8_t from, uint8_t to, uint8_t n)
{
    int8_t d;

    if (n == 255)
        return to;
    d = (int8_t)(to - from);
    if (d < 0)
        return from - (uint8_t)((uint16_t)((uint8_t)-d * n) >> 8);
    return from + (uint8_t)((uint16_t)((uint8_t)d * n) >> 8);
}

static void start(void)
{
    ZXN_NEXTREG(0x68, 0x80);                /* no ULA */
    ZXN_NEXTREG(0x4A, 0x00);
    ZXN_NEXTREG(0x14, 0xE3);
    ZXN_NEXTREG(0x70, 0x00);                /* Layer 2: 256x192, 8 bits */
    ZXN_NEXTREG(0x12, 9);                   /* PAGE_L2, as a bank of 16K */
    ZXN_NEXTREG(0x16, 0x00);
    ZXN_NEXTREG(0x71, 0x00);
    place_start();
    things_start();
    panel_start();
    ZXN_NEXTREG(0x69, 0x80);
}

void *view_run(void *request)
{
    const view_request_t *q = request;
    uint8_t n = (uint8_t)q->n;

    switch (q->what) {
    case V_START:
        start();
        break;
    case V_SCENE:
        things_clear();
        curtain_to(0);
        place_scene();
        things_scene();
        panel_pass();
        break;
    case V_PASS:
        place_pass();
        things_pass();
        panel_pass();
        break;
    case V_FRAME:
        place_frame(n);
        things_frame(n);
        break;
    case V_CURTAIN:
        panel_values();
        curtain_to(n);
        break;
    case V_BLANK:
        things_clear();
        place_blank();
        break;
    case V_SAY:
        text_say(q->n);
        break;
    case V_MENU:
        text_menu(n);
        break;
    }
    return 0;
}
