/* Runs the rules with the keys that the Next had, and compares the state after each pass.
 *
 *   replay MEMORY PASSES FIRST [STAGE STREET] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules/rules.h"

uint8_t orig[65536];
static FILE *f;
static long n, skip;
static int stage = -1, street, bad;
static uint8_t r[345];

static void same(const char *what, int k, int a, int b)
{
    if (a != b && bad++ < 12)
        printf("pass %ld: %s %d is %x here and %x on the Next\n", n, what, k, a, b);
}

static void finish(void)
{
    printf("%ld passes, mode %d, stage %d%s\n", n, game.mode, game.stage, bad ? ", NOT equal" : ", equal");
    exit(bad != 0);
}

void pass_show(void)
{
    int k, j;

    if (++n < skip)
        return;
    if (fread(r, 1, sizeof r, f) != sizeof r || bad)
        finish();
    for (k = 0; k < 47; ++k)
        same("byte of game", k, ((uint8_t *)&game)[k], r[2 + k]);
    for (k = 0; k < 112; ++k)
        same("byte of things", k, ((uint8_t *)things)[k], r[49 + k]);
    for (k = 0; k < SHOTS; ++k) {
        const uint8_t *p = r + 161 + 9 * k;
        uint16_t v[4] = { shots[k].x, shots[k].y, shots[k].dx, shots[k].dy };

        same("owner of shot", k, shots[k].owner, p[0]);
        for (j = 0; j < 4; ++j)
            same("word of shot", 10 * k + j, v[j], p[1 + 2 * j] | p[2 + 2 * j] << 8);
    }
    for (k = 0; k < 25; ++k)
        same("byte of beams", k, ((uint8_t *)beams)[k], r[314 + k]);
    same("seed", 0, rnd_seed, r[339] | r[340] << 8);
    same("count", 0, rnd_count, r[341] | r[342] << 8 | r[343] << 16);
    keys = r[0];
    if (game.mode == M_STREET && stage >= 0) {
        game.stage = stage;
        game.street = street;
        game.scroll = 16;
        game.map = orig[0xD348 + 2 * street] | orig[0xD349 + 2 * street] << 8;
        stage = -1;
    }
}

void sound(uint8_t k) { (void)k; }
void curtain(uint8_t k) { (void)k; }
void scene(void) { }
void say(uint16_t a, uint16_t b) { (void)a; (void)b; }
void pause_for(uint8_t k) { (void)k; if (game.mode == M_TEXT && n > 60 && game.map > 0x63D0) finish(); }
uint8_t key_enter(void) { return 0; }
uint8_t key_any(void) { return 0; }
uint8_t key_digit(void) { return 0; }
void title_wait(void) { }

int main(int argc, char **argv)
{
    FILE *m = fopen(argv[1], "rb");

    if (argc < 4 || !m || fread(orig, 1, 65536, m) != 65536 || !(f = fopen(argv[2], "rb")))
        return 2;
    skip = atol(argv[3]);
    if (argc > 5) {
        stage = atoi(argv[4]);
        street = atoi(argv[5]);
    }
    rules_forever();
    return 0;
}
