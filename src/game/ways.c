/* Main memory: the ways to the banks. */
#include <stdint.h>

#include "mem/mem.h"
#include "game/machine.h"
#include "game/pages.h"
#include "view/view.h"

void *view_run(void *request);
void *rules_run(void);

uint16_t text_from;

typedef struct {
    uint8_t what;
    uint16_t n;
} request_t;

void view_do(uint8_t what, uint16_t n)
{
    request_t q;

    q.what = what;
    q.n = n;
    sp_far16_ptr(view_run, &q, SP_BANK16(BANK_VIEW));
}

void rules_do(void)
{
    sp_far16(rules_run, SP_BANK16(BANK_RULES));
}
