/* The rules: streets, the flight, the store, the fights, and the order of it all.
 *
 * A pass is one turn of the original's main loop, and pass_show ends it. Everything here is
 * equal to the original after each pass, also the order of the random numbers. */
#include <string.h>
#include "rules/rules.h"

#define HERO things[0]
#define RIVAL things[3]
#define MISSILE things[6]

/* The characters of the map around the playfield, 24 to a row from the block row at the top
 * on. Below the 24 rows that the original keeps, nothing stops anybody. */
#define ROWS 24
static uint8_t cells_body[ROWS * 24 + 256];
/* WORKAROUND(z88dk bank-array-integer-range): the plain form is an array alone. z80asm warns
 * "integer range" for an index into an array of a bank, so each has a pointer to it. */
static uint8_t *const cells = cells_body;

/* --- random numbers --------------------------------------------------------*/

/* The original's generator also takes in what the accumulator has at the call. So each call
 * here gives that value. */
static uint8_t count(void)
{
    ++rnd_count;
    return (uint8_t)rnd_count | (uint8_t)((uint16_t)rnd_count >> 8);
}

static uint8_t rnd(uint8_t a)
{
    uint16_t s = rnd_seed + (uint16_t)rnd_count, d = (uint16_t)(rnd_count >> 16), t = s + 0x0D;

    if (t < 0x0D)
        ++d;
    s = t + d;
    d = (uint16_t)(rnd_count >> 16);
    a ^= (uint8_t)s ^ (uint8_t)(d >> 8) ^ (uint8_t)d ^ (uint8_t)(s >> 8);
    rnd_seed = (s & 0xFF00) | a;
    count();
    return a;
}

/* The end of a pass. */
static void show(void)
{
    pass_show();
    count();
}

/* --- the panel -------------------------------------------------------------*/

static void score_add(uint16_t amount)
{
    uint8_t n = 8, c = 0, d;

    do {
        --n;
        d = game.score[n] + SCORES(amount + n) + c;
        c = 0;
        if (d >= 10) {
            d -= 10;
            c = 1;
        }
        game.score[n] = d;
    } while (n);
}
#define SCORE_50   0xC7EF
#define SCORE_500  0xC7FF
#define SCORE_100  0xC7F7
#define SCORE_KICK 0xC807
#define SCORE_PLACE 0xC80F
#define SCORE_FIGHT 0xC817
#define SCORE_END  0xC81F

static void hurt(uint8_t n)
{
    while (n && !leaving) {
        --n;
        if (!game.sword)
            return;
        if (!--game.sword) {
            if (!game.lives) {
                leaving = L_OVER;
                return;
            }
            --game.lives;
            game.sword = FULL_SWORD;
        }
    }
}

static void hurt_rival(uint8_t n)
{
    if (game.fight == 3)
        return;                     /* nothing hurts Skeletor */
    while (n && game.staff) {
        --n;
        --game.staff;
    }
}

static void clock(void)
{
    if (--game.tick)
        return;
    if (game.late) {
        leaving = L_OVER;
        return;
    }
    game.tick = 10;
    game.colon ^= 1;
    if (game.colon & 1)
        return;
    if (game.units--)
        return;
    game.units = 9;
    if (game.tens--)
        return;
    game.tens = 5;
    if (game.minutes--)
        return;
    game.late = 1;
    game.minutes = game.tens = game.units = 0;
}

static uint8_t clock_is(uint8_t m, uint8_t t)
{
    return game.minutes == m && game.tens == t && !game.units;
}

static void clock_set(uint8_t m, uint8_t t)
{
    game.minutes = m;
    game.tens = t;
    game.units = 0;
}

/* --- the map ---------------------------------------------------------------*/

/* The original keeps these characters at 0x5B00 and works in them. */
static void cells_take(void)
{
    uint16_t at = game.map + (game.scroll >> 5);
    const uint8_t *row, *block;
    uint8_t r, c, n, *to = cells, *p;

    for (r = 6; r; --r, to += 72) {
        row = &ORIG(0x7400 + ((uint16_t)ORIG(at) << 3));
        ++at;
        for (c = 6; c; --c) {
            block = &ORIG(0x6400 + ((uint16_t)*row++ << 4));
            for (n = 4; n; --n, ++to) {
                p = to;
                *p = *block++;
                p += 24;
                *p = *block++;
                p += 24;
                *p = *block++;
                p += 24;
                *p = *block++;
            }
        }
    }
}

static void cells_show(void)
{
    game.row = (uint8_t)game.scroll >> 3 & 3;
    game.fine = (uint8_t)game.scroll & 7;
}

/* What is under the feet of a thing at x, y: a character that stops it, or 0. */
static uint8_t solid(const thing_t *t, uint8_t x, uint8_t y)
{
    uint8_t a = (uint8_t)(game.fine + y + t->h - 2) >> 3;
    const uint8_t *p = cells + ((uint16_t)game.row + a) * 24 - 24 + (x >> 3);
    uint8_t n = t->kind & 1 ? 1 : t->kind & 2 ? 2 : 3;

    if (x & 7)
        ++n;
    do {
        a = *p++;
        if (a && a < 0x68)
            return a;
    } while (--n);
    return 0;
}

static void draw_place(void)
{
    cells_take();
    cells_show();
    scene();
}

/* --- all things ------------------------------------------------------------*/

static void nothing(void)
{
    memset(shots, 0, sizeof shots);
    memset(beams, 0, 3 * sizeof(beam_t));       /* the original forgets the last two */
    memset(things, 0, sizeof things);
}

static void gone(thing_t *t)
{
    t->kind = 0;
    t->type = T_NONE;
}

static thing_t *thing_free(void)
{
    thing_t *t;

    for (t = things + 1; t != things + 5; ++t)
        if (!t->type)
            return t;
    return 0;
}

static shot_t *shot_free(void)
{
    shot_t *s;

    for (s = shots; s != shots + SHOTS; ++s)
        if (!s->owner)
            return s;
    return 0;
}

static void burst(thing_t *t, uint8_t n)
{
    t->type = T_BURST;
    t->p[0] = n;
    t->h = 0x18;
}

static uint8_t width(const thing_t *t)
{
    return (t->kind == 4 ? 3 : t->kind) << 3;
}

/* Is the point in the thing? */
static uint8_t holds(const thing_t *t, uint8_t x, uint8_t y)
{
    if (t->x >= x || t->y >= y)
        return 0;
    if ((uint8_t)(t->y + t->h) < y)
        return 0;
    return (uint8_t)(t->x + width(t)) >= x;
}

static uint8_t spans(uint8_t a, uint8_t wa, uint8_t b, uint8_t wb)
{
    if (a < b)
        return (uint8_t)(a + wa) >= b;
    return a < (uint8_t)(b + wb);
}

static uint8_t touch(const thing_t *a, const thing_t *b)
{
    return spans(a->x, width(a), b->x, width(b)) && spans(a->y, a->h, b->y, b->h);
}

/* --- shots -----------------------------------------------------------------*/

/* A shot at the hero. When he is 128 pixels away or more, the shot that was last in this slot
 * goes on from where it ended: a fault of the original. */
static void shoot(const thing_t *t)
{
    shot_t *s = shot_free();
    int16_t dx, dy;
    uint8_t n, left = 0, up = 0;

    if (!s)
        return;
    s->owner = 1;
    dx = (int16_t)HERO.x - t->x;
    if (dx < 0) {
        left = 1;
        dx = -dx;
        if (dx > 128)
            return;
    } else if (dx > 127)
        return;
    dy = (int16_t)HERO.y - t->y;
    if (dy < 0) {
        up = 1;
        dy = -dy;
        if (dy > 128)
            return;
    } else if (dy > 127)
        return;
    dx = (int16_t)((uint16_t)dx << 8);
    dy = (int16_t)((uint16_t)dy << 8);
    for (n = 8; n; --n) {
        if ((uint8_t)((uint16_t)dx >> 8) < 8 && (uint8_t)((uint16_t)dy >> 8) < 8)
            break;
        dx >>= 1;
        dy >>= 1;
    }
    if (left)
        dx = -dx;
    if (up)
        dy = -dy;
    s->x = (uint16_t)(uint8_t)(t->x + 6) << 8;
    s->y = (uint16_t)(uint8_t)(t->y + 6) << 8;
    s->dx = dx;
    s->dy = dy + (uint8_t)game.moved;
}

static void splinter(const thing_t *t, uint8_t dx, uint8_t dy)
{
    shot_t *s = shot_free();

    if (!s)
        return;
    s->owner = 1;
    s->x = (uint16_t)(uint8_t)(t->x + 4) << 8;
    s->y = (uint16_t)(uint8_t)(t->y + 4) << 8;
    s->dx = (uint16_t)dx << 8;
    s->dy = (uint16_t)dy << 8;
}

static void splinters(const thing_t *t)
{
    splinter(t, 8, 8);
    splinter(t, 8, 0xF8);
    splinter(t, 0xF8, 8);
    splinter(t, 0xF8, 0xF8);
}

static void shots_move(void)
{
    shot_t *s;
    uint16_t v;

    for (s = shots; s != shots + SHOTS; ++s) {
        if (!s->owner)
            continue;
        v = s->x + s->dx;
        if (v >= 0xBB00) {
            s->owner = 0;
            continue;
        }
        s->x = v;
        v = s->y + s->dy + ((uint16_t)(uint8_t)game.moved << 8);
        if (v >= 0x9B00) {
            s->owner = 0;
            continue;
        }
        s->y = v;
    }
}

static void beams_move(void)
{
    beam_t *b;
    uint8_t v;

    memcpy(beams_seen, beams, sizeof beams);
    for (b = beams; b != beams + BEAMS; ++b) {
        if (!b->on)
            continue;
        if (!(b->dy & 0x80)) {
            v = b->y + b->dy;
            if (v >= 0x96) {
                b->on = 0;
                continue;
            }
            b->y = v;
            if ((uint8_t)(v + b->len) >= 0xA0)
                b->len = 0xA0 - v;
        } else if (!b->y) {
            b->len += b->dy;
            if (!b->len || b->len & 0x80)
                b->on = 0;
        } else {
            b->y += b->dy;
            if (b->y & 0x80)
                b->y = 0;
        }
    }
}

/* Returns what the original leaves in the accumulator. */
static uint8_t fire(void)
{
    shot_t *s;
    beam_t *b;

    if (!(keys & K_FIRE)) {
        game.fired = 0;
        return 0;
    }
    if (game.fired)
        return 1;
    game.fired = 1;
    if (game.store) {
        sound(S_STORE_SHOT);
        s = shots + game.next_shot;
        s->owner = 2;
        s->x = (s->x & 0xFF) | (uint16_t)(uint8_t)(HERO.x + 5) << 8;
        s->y = (s->y & 0xFF) | (uint16_t)(uint8_t)(HERO.y + 5) << 8;
        s->dx = (s->dx & 0xFF00) | 6;           /* the passes it stays */
        if (++game.next_shot >= 8)
            game.next_shot = 0;
        return game.next_shot;
    }
    if (game.flight) {
        for (b = beams; b->on;)
            if (++b == beams + BEAMS)
                return 0;
        sound(S_BEAM);
        b->on = 1;
        b->x = HERO.x + 6;
        b->len = 0x14;
        if (game.face) {
            b->y = HERO.y - 0x14;
            b->dy = 0xF0;
        } else {
            b->y = HERO.y + 0x10;
            b->dy = 0x10;
        }
        return 0;
    }
    s = shot_free();
    if (!s)
        return 0;
    sound(S_SHOT);
    s->owner = 2;
    s->x = (uint16_t)(uint8_t)(HERO.x + 6) << 8;
    s->y = (uint16_t)(uint8_t)(HERO.y + 8) << 8;
    s->dx = game.face & 2 ? 0x0800 : game.face & 8 ? 0xF800 : 0;
    s->dy = game.face & 1 ? 0x0800 : game.face & 4 ? 0xF800 : 0;
    return 0;
}

/* One shot of `owner` hits the thing. */
static void shots_hit(thing_t *t, uint8_t owner)
{
    shot_t *s;

    for (s = shots; s != shots + SHOTS; ++s) {
        if (s->owner != owner || !holds(t, (uint8_t)(s->x >> 8) + 2, (uint8_t)(s->y >> 8) + 2))
            continue;
        s->owner = 0;
        if (t->type == T_HERO) {
            hurt(2);
            if (leaving)
                return;
            ++game.stun;
            sound(S_HURT);
            return;
        }
        if (game.store) {
            if (++game.units == 10) {
                ++game.tens;
                game.units = 0;
            }
            ++game.hits;
        }
        burst(t, 5);
        splinters(t);
        score_add(SCORE_50);
        sound(S_BURST);
        return;
    }
}

static void enemies_hit(void)
{
    thing_t *t;

    for (t = things + 1; t != things + 5; ++t)
        if (t->kind && t->type != T_BURST && t->type)
            shots_hit(t, 2);
}

static void hero_touches(void)
{
    thing_t *t;

    for (t = things + 1; t != things + 5; ++t) {
        if (t->type == T_BURST || t->type == T_SAUCER || !t->kind || !touch(&HERO, t))
            continue;
        if (t->type == T_SWORD) {
            gone(t);
            game.sword = FULL_SWORD;
            continue;
        }
        t->type = T_BURST;
        t->p[0] = 5;
        hurt(2);
        if (leaving)
            return;
        game.stun += 2;
        score_add(SCORE_50);
        sound(S_BURST);
    }
}

static void beams_hit(void)
{
    thing_t *t;
    beam_t *b;

    for (t = things + 1; t != things + 5; ++t) {
        if (t->type != T_FLYER)
            continue;
        for (b = beams; b != beams + BEAMS; ++b) {
            if (!b->on)
                continue;
            if (holds(t, b->x, b->y)) {
                b->on = 0;
                burst(t, 5);
            } else if (holds(t, b->x, b->y + b->len)) {
                score_add(SCORE_50);
                b->on = 0;
                t->type = T_BURST;
                t->p[0] = 1;
            }
        }
    }
}

/* --- who comes -------------------------------------------------------------*/

static void flyer(void)
{
    thing_t *t = thing_free();
    uint8_t x, v = (uint8_t)game.speed;

    if (!t)
        return;
    x = 0;
    do
        x = rnd(x);
    while (x >= 0xB0);
    t->x = x;
    if (v & 0x80 || (!v && rnd(0) & 1)) {
        t->y = 0;
        t->p[2] = v + 1;
    } else {
        t->y = 0x90;
        t->p[2] = v - 1;
    }
    t->type = T_FLYER;
    t->kind = 2;
    t->h = 0x18;
    t->p[0] = 0;
    if (game.flight)
        return;
    t->p[1] = 0x3C;
    t->type = T_SAUCER;
    t->p[4] = rnd(0) & 1;
}

static void soldier(uint8_t x, uint8_t y)
{
    thing_t *t = thing_free();

    if (!t)
        return;
    t->x = x & 0xF8;
    t->y = y;
    t->kind = 2;
    t->h = 0x18;
    t->pic = (uint16_t)y << 8 | x;
    t->flip = 0;
    t->type = T_SOLDIER;
    t->p[0] = 0;
    if (!t->p[1] || t->p[1] & 0x80)
        t->p[1] = 3;
}

static void enemies_come(void)
{
    uint8_t x, y, n;
    uint16_t at;

    if (game.flight) {
        if (rnd(1) < 0x40)
            flyer();
        return;
    }
    if (rnd(0) >= 0x10)
        return;
    n = game.minutes;
    if (n < 6) {
        n = rnd(n);
        if (n < 0x60) {
            flyer();
            return;
        }
    }
    n = rnd(n);
    if (n < 5) {
        x = rnd(n);
        if (x >= 0xB0)
            x -= 0xB0;
        y = rnd(x);
        if (y >= 0x90)
            y -= 0x90;
        soldier(x, y);
    } else {
        at = 0xC2D3 + ((rnd(n) & 3) << 3);
        for (n = 4; n; --n, at += 2)
            soldier(RINGS(at), RINGS(at + 1));
    }
    sound(S_ARRIVE);
}

/* A sword that gives all energy back. */
static void sword_comes(void)
{
    thing_t *t;
    uint8_t x;

    if (rnd(0) != 1)
        return;
    t = thing_free();
    if (!t)
        return;
    x = 0;
    do
        x = rnd(x);
    while (x >= 0x90);
    t->x = x & 0xF8;
    if (!(uint8_t)game.moved)
        return;
    t->y = (uint8_t)game.moved & 0x80 ? 0x90 : 8;
    t->h = 8;
    t->pic = 0xA0BA;
    t->flip = 0;
    if (solid(t, t->x, t->y))
        return;
    t->kind = 2;
    t->type = T_SWORD;
}

/* --- a pass of each type ---------------------------------------------------*/

static void chord_found(uint16_t score, uint8_t by_street);

static void chord_in_street(void)
{
    uint16_t at;

    switch (game.street) {
    case 0x09: at = 0x7722; break;
    case 0x15: at = 0x772B; break;
    case 0x21: at = 0x7732; break;
    case 0x2A: at = 0x773B; break;
    default:
        leaving = L_QUIT;
        return;
    }
    ORIG(at) = 0;
    chord_found(SCORE_500, 1);
}

static void hero_walks(thing_t *t)
{
    uint8_t x = t->x, y = t->y, c;

    if (game.stun) {
        --game.stun;
        t->p[2] = 0xFF;
        return;
    }
    if (!(keys & 15)) {
        t->p[2] = 0xFF;
        return;
    }
    game.want = 0;
    if (keys & K_RIGHT) {
        game.want = 2;
        x += 4;
        if (x >= 0xB0) {
            x = 0xB0;
            game.out_right = 0xFF;
        }
    } else if (keys & K_LEFT) {
        game.want = 8;
        x -= 4;
        if (x >= 0xC0) {
            x = 0;
            game.out_left = 0xFF;
        }
    }
    if (keys & K_UP) {
        game.want |= 4;
        c = solid(t, x, y - 4);
    } else {
        if (keys & K_DOWN)
            game.want |= 1;
        c = solid(t, x, y);
    }
    if (c) {
        if (c >= 0x65)
            chord_in_street();
        return;
    }
    t->x = x;
    if (keys & K_UP)
        game.speed = (uint16_t)-4;
    else if (keys & K_DOWN)
        game.speed = 4;
}

static void hero_flies(thing_t *t)
{
    uint8_t v = game.drift, x;

    if (keys & K_RIGHT) {
        v += 2;
        if (!(v & 0x80) && v >= 0x10)
            v = 0x10;
    } else if (keys & K_LEFT) {
        v -= 2;
        if (v & 0x80 && v < 0xF0)
            v = 0xF0;
    }
    if (keys & K_UP) {
        game.face = 1;
        x = t->y + 8;
        t->y = x < 0x70 ? x : 0x70;
        game.speed -= 2;
        if (game.speed & 0x8000 && (uint8_t)game.speed < 0xF0)
            game.speed = 0xFFF0;
    } else if (keys & K_DOWN) {
        game.face = 0;
        x = t->y - 8;
        t->y = x >= 0x20 ? x : 0x20;
        game.speed += 2;
        if (!(game.speed & 0x8000) && (uint8_t)game.speed >= 0x10)
            game.speed = 0x10;
    }
    x = t->x + v;
    if (x >= 0xB0) {                /* he bounces off the edge */
        x = v & 0x80 ? 0 : 0xB0;
        v = -v;
    }
    t->x = x;
    if (v)
        v += v & 0x80 ? 1 : 0xFF;
    game.drift = v;
}

static void hero(thing_t *t)
{
    game.out_left = game.out_right = 0;
    if (game.flight)
        hero_flies(t);
    else
        hero_walks(t);
}

static void soldier_pass(thing_t *t)
{
    uint8_t y = t->y - (uint8_t)game.speed;

    if (y >= 0x90) {
        gone(t);
        return;
    }
    t->y = y;
    if (t->p[0] + 1 >= 0x30) {
        gone(t);
        return;
    }
    ++t->p[0];
    if (solid(t, t->x, t->y)) {
        gone(t);
        return;
    }
    if (--t->p[1])
        return;
    y = (uint8_t)((0x0F - game.minutes) << 2);
    t->p[1] = y + (rnd(y) & 7);
    shoot(t);
}

/* A flyer follows the hero from side to side, and swings around the middle line. */
static void flyer_pass(thing_t *t)
{
    uint8_t n = t->p[1] + 1, v = (uint8_t)game.speed;

    if (n >= 0x40) {
        shoot(t);
        n = t->type == T_SAUCER && game.minutes >= 4 ? 0x18 : 0x38;
    }
    t->p[1] = n;
    n = t->p[0] + (HERO.x < t->x ? 0xFF : 1);
    if (n < 8 || n >= 0xF8)
        t->p[0] = n;
    n = t->p[0] + t->x;
    if (n >= 0xB0) {
        t->p[0] = 0;
        return;
    }
    t->x = n;
    n = t->y + t->p[2] - v;
    if (n >= 0x90) {
        gone(t);
        return;
    }
    t->y = n;
    if (n <= 0x50) {
        n = t->p[2] + 1;
        if (v && !(v & 0x80))
            ++n;
        if (n & 0x80 || n < 0x14)
            t->p[2] = n;
    } else {
        n = t->p[2] - 1;
        if (v & 0x80)
            --n;
        if (!(n & 0x80) || n >= 0xEC)
            t->p[2] = n;
    }
}

static void burst_pass(thing_t *t)
{
    uint8_t y = t->y - (uint8_t)game.speed;

    if (y >= 0x90) {
        gone(t);
        return;
    }
    t->y = y;
    if (--t->p[0] & 0x80)
        gone(t);
}

/* The speed of the sight along one axis: 4 at once, then 1 more each pass, to 8. */
static uint8_t sight_speed(uint8_t v, uint8_t more, uint8_t less)
{
    if (less) {
        if (!v)
            return 0xFC;
        --v;
        if (!(v & 0x80))
            return 0xFC;
        return v < 0xF8 ? 0xF8 : v;
    }
    if (more) {
        if (!v)
            return 4;
        ++v;
        if (v & 0x80)
            return 4;
        return v < 8 ? v : 8;
    }
    return v;
}

static void sight_pass(thing_t *t)
{
    uint8_t dx = t->p[0], dy = t->p[1], v;

    if (!(keys & 31)) {
        t->p[0] = t->p[1] = 0;
        return;
    }
    if (!(keys & 3))
        dx = 0;
    else if (!(keys & 12))
        dy = 0;
    if (keys & K_LEFT)
        dx = sight_speed(dx, 0, 1);
    if (keys & K_RIGHT)
        dx = sight_speed(dx, 1, 0);
    if (keys & K_UP)
        dy = sight_speed(dy, 0, 1);
    if (keys & K_DOWN)
        dy = sight_speed(dy, 1, 0);
    v = t->x + dx;
    if (v < 0xB0)
        t->x = v;
    else
        dx = 0;
    v = t->y + dy;
    if (v < 0x98)
        t->y = v;
    else
        dy = 0;
    t->p[0] = dx;
    t->p[1] = dy;
}

/* A shooter comes up in a window, waits, shoots, and goes down. */
static void shooter_pass(thing_t *t)
{
    switch (t->p[0]) {
    case 0:
        t->y -= 2;
        t->h += 2;
        if (t->h == 0x10)
            t->p[0] = 1;
        return;
    case 1:
        if (--t->p[1])
            return;
        t->p[0] = 2;
        hurt(1);
        t->pic = 0x80A0;
        sound(S_HURT);
        return;
    case 2:
        if (++t->p[1] >= 5)
            t->p[0] = 3;
        return;
    }
    t->y += 2;
    t->h -= 2;
    t->pic = 0x8060;
    if (!t->h)
        gone(t);
}

/* A runner on the street in front, with the flash of his gun as thing 5. */
static void runner_pass(thing_t *t)
{
    thing_t *f = things + 5;
    uint8_t v;

    if (--t->p[1] & 0x80) {
        t->p[1] = (rnd(T_RUNNER) & 0x1F) + 4;
        f->x = t->x;
        f->y = t->y;
        f->kind = 2;
        f->h = 0x18;
        f->pic = 0x7C00;
        f->flip = 0;
        f->type = T_WAIT;
        f->p[0] = 5;
    }
    v = t->flip ? 4 : 0xFC;
    t->x += v;
    if (t->x >= 0xB0) {
        gone(t);
        gone(f);
        return;
    }
    f->x = t->x + (t->flip ? 6 : 0xFC);
}

static void shooter_comes(void)
{
    thing_t *t, *o;
    uint8_t n;

again:
    t = thing_free();
    if (!t)
        return;
    n = rnd(count()) & 7;
    if (!n) {
        t->y = 0x7A;
        t->kind = 2;
        t->h = 0x18;
        t->type = T_RUNNER;
        if (rnd(count()) & 1) {
            t->x = 0;
            t->flip = 1;
        } else {
            t->x = 0xB0;
            t->flip = 0;
        }
        return;
    }
    for (o = things + 1; o != things + 5; ++o)
        if (o->type == T_SHOOTER && o->p[2] == n)
            goto again;             /* that window has one */
    t->p[2] = n;
    t->x = WINDOWS(0xA93F + 2 * n);
    t->y = WINDOWS(0xA940 + 2 * n);
    t->kind = 2;
    t->h = 0;
    t->pic = 0x8060;
    t->flip = 0;
    t->type = T_SHOOTER;
    t->p[0] = 0;
    t->p[1] = (rnd(t->y) & 0x1F) + 10;
}

/* --- the fights ------------------------------------------------------------
 *
 * A fighter is three things in a row: the body, the legs and a fist or a foot. p[0] is the
 * time that is left of a move, p[1] the move, p[2] and p[3] the address of his table of
 * moves, p[4] passes that he goes on walking, p[5] the way. */

enum { A_STAND, A_RIGHT, A_LEFT, A_PUNCH, A_KICK, A_DUCK, A_HIT, A_FALLS, A_BACK, A_BACKS, A_BLOW, A_BURNT, A_THROW };

static uint8_t least(uint8_t x)     /* 4 is the left edge */
{
    return x < 4 ? 4 : x;
}

static uint8_t most(uint8_t x)
{
    return x < 0xA8 ? x : 0xA8;
}

static void move_on(thing_t *t)
{
    uint8_t m = t->p[1], x;

    if (!m)
        return;
    if (!t->p[0]) {
        t->p[1] = 0;
        return;
    }
    --t->p[0];
    x = t->x;
    if (m == A_FALLS || m == A_RIGHT)
        x = most(x + 2);
    else if (m == A_HIT || m == A_LEFT)
        x = least(x - 2);
    else if (m == A_BURNT || (t->type != T_FIGHTER && m == A_PUNCH) || m == A_BACK)
        x = least(x - 1);
    else if (m == A_BACKS)
        x = most(x + 1);
    else
        return;
    t->x = x;
    t[1].x = x;
}

static void fighter_pass(thing_t *t)
{
    uint8_t m = A_STAND, n = 8;

    if (!t->p[0]) {
        if (keys & K_RIGHT) {
            m = A_RIGHT;
            n = 1;
        } else if (keys & K_LEFT) {
            m = A_LEFT;
            n = 1;
        } else if (keys & K_UP)
            m = A_PUNCH;
        else if (keys & K_FIRE)
            m = A_KICK;
        else if (keys & K_DOWN) {
            m = A_DUCK;
            n = 6;
        }
        t->p[1] = m;
        if (!m)
            return;
        t->p[0] = n;
    }
    move_on(t);
}

static void missile_throw(const thing_t *t)
{
    if (MISSILE.type)
        return;
    MISSILE.x = t->x;
    MISSILE.y = t->y + 8;
    MISSILE.kind = 2;
    MISSILE.h = 10;
    MISSILE.pic = game.fight == 3 ? 0x96BA : 0x967A;
    MISSILE.flip = 0;
    MISSILE.type = T_MISSILE;
}

static void rival_strikes(thing_t *t, uint8_t a)
{
    t->p[0] = 8;
    t->p[1] = A_KICK;
    if (rnd(a) < game.chance[1]) {
        move_on(t);
        return;
    }
    t->p[1] = A_PUNCH;
    if (game.fight == 1 && rnd(1) >= 0x80) {
        t->p[1] = A_BLOW;
        t->p[0] = 12;
    }
    move_on(t);
}

/* He is close to the hero. */
static void rival_near(thing_t *t)
{
    uint8_t a = t->x;

    if (a < 0xA0) {
        a = rnd(a);
        if (a >= game.chance[0])
            return;
    }
    rival_strikes(t, a);
}

static void rival_pass(thing_t *t)
{
    uint8_t a;

    if (t->p[1] == A_BACKS) {
        a = rnd(A_BACKS);
        if (a < game.chance[4]) {
            rival_strikes(t, a);
            return;
        }
    }
    if (t->p[0]) {
        move_on(t);
        return;
    }
    if (t->p[4]) {
        if (t->p[5] != 1 && t->x < (uint8_t)(HERO.x + 0x20)) {
            t->p[4] = 0;
            rival_near(t);
            return;
        }
        --t->p[4];
        t->p[1] = t->p[5];
        if (t->p[5] == 1 && t->x >= 0x90)
            t->p[4] = 0;
        t->p[0] = 2;
        move_on(t);
        return;
    }
    if (t->x < (uint8_t)(HERO.x + 0x1C)) {
        rival_near(t);
        return;
    }
    a = t->x - HERO.x;
    if (a >= 0x18) {
        a = rnd(a);
        if (a < game.chance[2]) {
            a = MISSILE.kind;
            if (!a) {
                missile_throw(t);
                t->p[0] = 4;
                t->p[1] = A_THROW;
                return;
            }
        }
    }
    a = rnd(a);
    if (a >= game.chance[3])
        return;
    a = (rnd(a) & 15) + 4;
    t->p[4] = a;
    t->p[5] = (rnd(a) & 1) + 1;
}

static void skeletor_pass(thing_t *t)
{
    if (rnd(T_SKELETOR) < 0x0C)
        missile_throw(t);
    if (t->p[0]) {
        move_on(t);
        return;
    }
    if (rnd(0) < 0x20) {
        t->p[0] = 4;
        t->p[1] = A_HIT;
        return;
    }
    t->p[0] = t->p[1] = 0;
}

static void missile_pass(thing_t *t)
{
    uint8_t x = t->x - 6;

    if (x >= 0xA0) {
        gone(t);
        return;
    }
    t->x = x;
    if (game.fight == 3)
        ++t->y;
}

static void falling_pass(thing_t *t)
{
    t->y += 12;
    if ((uint8_t)(t->y + t->h) < 0xA0)
        return;
    gone(t);
    things[2].kind = 0;
}

static void blows(void)
{
    uint8_t near, a = HERO.p[1];

    if (a != A_DUCK && MISSILE.type == T_MISSILE && MISSILE.x < (uint8_t)(HERO.x + 0x18) && HERO.x < MISSILE.x) {
        MISSILE.type = T_BURST;
        MISSILE.p[0] = 4;
        MISSILE.x -= 8;
        MISSILE.y -= 10;
        MISSILE.h = 0x18;
        if (game.fight == 3) {
            HERO.p[0] = 10;
            HERO.p[1] = A_BURNT;
            hurt(4);
        } else {
            HERO.p[0] = 6;
            HERO.p[1] = A_BACK;
            hurt(3);
        }
        sound(S_BLOW);
        return;
    }
    if (RIVAL.x < (uint8_t)(HERO.x + 12)) {     /* they walked into each other */
        HERO.p[0] = RIVAL.p[0] = 4;
        HERO.p[1] = A_HIT;
        RIVAL.p[1] = A_FALLS;
        score_add(SCORE_50);
        return;
    }
    near = RIVAL.x < (uint8_t)(HERO.x + 0x1C);
    if (a && HERO.p[0] == 4) {
        if (a == A_PUNCH) {
            if (near) {
                hurt_rival(3);
                RIVAL.p[0] = 6;
                RIVAL.p[1] = A_BACKS;
                score_add(SCORE_500);
                sound(S_BLOW);
                return;
            }
        } else if (a == A_KICK && near) {
            hurt_rival(2);
            score_add(SCORE_KICK);
            sound(S_BLOW);
            return;
        }
    }
    a = RIVAL.p[1];
    if (!a || RIVAL.p[0] != 4)
        return;
    if (a == A_BLOW || a == A_PUNCH) {
        if (HERO.p[1] == A_DUCK || !near)
            return;
        HERO.p[0] = 6;
        HERO.p[1] = A_BACK;
        hurt(2);
        sound(S_BLOW);
    } else if (a == A_KICK && near) {
        hurt(2);
        sound(S_BLOW);
    }
}

/* The last fight is on a platform. Whoever is at the edge falls. */
static void blows_last(void)
{
    thing_t *t;

    if (HERO.x < 0x10)
        t = things;
    else if (RIVAL.x >= 0x98)
        t = things + 3;
    else {
        blows();
        return;
    }
    t[0].type = t[1].type = T_FALLING;
    sound(S_BLOW);
}

static void rival_beaten(void)
{
    thing_t *t = things + 3;

    if (game.staff || t->type != T_RIVAL)
        return;
    things[5].kind = 0;
    t->x += 4;
    t[1].x = t->x;
    t->y -= 2;
    t[1].y -= 1;
    t[0].kind = t[1].kind = 2;
    burst(t, 5);
    burst(t + 1, 5);
}

static uint16_t word_fight(uint16_t a)
{
    return FIGHT(a) | (uint16_t)FIGHT(a + 1) << 8;
}

static void fighter_picture(thing_t *t)
{
    uint8_t m = t->p[1], n = t->p[0];
    uint16_t at = word_fight((t->p[2] | (uint16_t)t->p[3] << 8) + 2 * m);

    if (m == A_RIGHT || m == A_LEFT)
        n = t->x >> 1 & 7;
    if (m != A_HIT && m != A_FALLS)
        n >>= 1;
    at += (uint16_t)n << 3;
    t->pic = word_fight(at);
    t[1].pic = word_fight(at + 2);
    n = FIGHT(at + 4);
    if (!n) {
        t[2].kind = 0;
        return;
    }
    t[2].x = t->x + n;
    t[2].y = t->y + FIGHT(at + 5);
    t[2].kind = 2;
    t[2].pic = word_fight(at + 6);
}

/* --- all types -------------------------------------------------------------*/

static void thing_pass(thing_t *t)
{
    switch (t->type) {
    case T_HERO:     hero(t); return;
    case T_SOLDIER:  soldier_pass(t); return;
    case T_SAUCER:
    case T_FLYER:    flyer_pass(t); return;
    case T_BURST:    burst_pass(t); return;
    case T_SIGHT:    sight_pass(t); return;
    case T_SHOOTER:  shooter_pass(t); return;
    case T_RUNNER:   runner_pass(t); return;
    case T_WAIT:
        if (--t->p[0] & 0x80)
            gone(t);
        return;
    case T_FIGHTER:  fighter_pass(t); return;
    case T_RIVAL:    rival_pass(t); return;
    case T_MISSILE:  missile_pass(t); return;
    case T_SKELETOR: skeletor_pass(t); return;
    case T_FALLING:  falling_pass(t); return;
    case T_SWORD: {
        uint8_t y = t->y - (uint8_t)game.speed;

        if (y >= 0x98)
            gone(t);
        else
            t->y = y;
        return;
    }
    }
}

static uint16_t word_anim(uint16_t a)
{
    return ANIM(a) | (uint16_t)ANIM(a + 1) << 8;
}

/* He turns an eighth in each pass, the short way. */
static void hero_picture(thing_t *t)
{
    uint8_t from, to, d;

    if (game.flight) {
        t->pic = game.face ? 0x8200 : 0x8260;
        return;
    }
    t->p[2] = (t->p[2] + 1) & 3;
    if (game.face != game.want) {
        from = ANIM(0xC5AB + game.face);
        to = ANIM(0xC5AB + game.want);
        d = to - from;
        if (d & 0x80 ? d >= 0xFC : d >= 4)
            --from;
        else
            ++from;
        game.face = ANIM(0xC5A3 + (from & 7));
    }
    t->pic = word_anim(0xC5BB + 2 * t->p[2] + ((uint16_t)ANIM(0xC5AB + game.face) << 3));
}

static void thing_picture(thing_t *t)
{
    uint8_t n;

    switch (t->type) {
    case T_HERO:
        hero_picture(t);
        return;
    case T_SOLDIER:
        n = t->p[0];
        if (n < 4)
            t->pic = word_anim(0xC4D0 + 2 * n);
        else if (n >= 0x2D)
            t->pic = word_anim(0xC4D0 + 2 * (0x30 - n));
        else {
            n = (uint8_t)(HERO.x - t->x) & 0x80 ? 8 : 2;
            n |= (uint8_t)(HERO.y - t->y) & 0x80 ? 4 : 1;
            t->pic = word_anim(0xC4D8 + 2 * n);
        }
        return;
    case T_FLYER:
        t->pic = (uint8_t)(HERO.y - t->y) & 0x80 ? 0x82C0 : 0x8320;
        return;
    case T_BURST:
        t->pic = word_anim(0xC507 + 2 * t->p[0]);
        return;
    case T_RUNNER:
        n = (t->p[0] + 1) & 3;
        t->p[0] = n;
        t->pic = RUNS(0xC44E + 2 * n) | (uint16_t)RUNS(0xC44F + 2 * n) << 8;
        return;
    case T_FIGHTER:
    case T_RIVAL:
    case T_SKELETOR:
        fighter_picture(t);
        return;
    case T_SAUCER:
        t->pic = t->p[4] ? 0xA05A : 0x9FFA;
        return;
    }
}

static void scroll_move(void)
{
    uint8_t turns = 0;

    game.scroll += game.speed;
    if (game.scroll & 0x8000)
        game.scroll = 0;
    if (!game.flight) {
        game.speed = 0;
        return;
    }
    if (!game.scroll) {
        game.scroll = 1;
        turns = 1;
    } else if (game.scroll >= 0x0800)
        turns = 1;
    else if (game.scroll >= 0x073A) {
        game.scroll = 0x073A;
        turns = 1;
    }
    if (turns)
        game.speed = -game.speed;
    if (game.speed & 0x8000)
        ++game.speed;
    else if (game.speed)
        --game.speed;
}

static void things_pass(void)
{
    uint8_t n;

    for (n = 0; n != THINGS; ++n) {
        thing_pass(things + n);
        if (leaving)
            return;
    }
    game.moved = -game.speed;
    if (!game.fight) {
        if (!game.store) {
            scroll_move();
            cells_take();
        }
        cells_show();
    }
    for (n = 0; n != THINGS; ++n)
        thing_picture(things + n);
}

/* --- places ----------------------------------------------------------------*/

static uint16_t kept_scroll, kept_map;

static void place_keep(void)
{
    kept_scroll = game.scroll;
    kept_map = game.map;
}

static void place_back(void)
{
    game.scroll = kept_scroll;
    game.map = kept_map;
}

static void place_set(uint8_t mode, uint16_t map, uint16_t scroll)
{
    game.mode = mode;
    game.map = map;
    game.scroll = scroll;
    game.speed = 0;
}

static void street_mode(void)
{
    game.mode = game.flight ? M_FLIGHT : M_STREET;
}

static void hero_in_street(void)
{
    HERO.x = 0x58;
    HERO.y = 0x48;
    HERO.kind = 2;
    HERO.h = 0x18;
    HERO.type = T_HERO;
    game.want = 4;
}

/* The hero left at one side. Which street comes next depends on how far down this one he is,
 * and not on the side. */
static void street_change(void)
{
    uint16_t at, y;

    if (!game.out_left && !game.out_right)
        return;
    game.out_left = game.out_right = 0;
    at = CITY(0xD2BE + 2 * game.street) | (uint16_t)CITY(0xD2BF + 2 * game.street) << 8;
    for (y = game.scroll + 0x1E; y >= 0xA0; y -= 0xA0)
        at += 2;
    game.street = CITY(at);
    game.map = CITY(0xD348 + 2 * game.street) | (uint16_t)CITY(0xD349 + 2 * game.street) << 8;
    game.scroll = 0x1E + CITY(at + 1) * 0xA0;
    curtain(0);
    nothing();
    hero_in_street();
    draw_place();
    game.want = game.face = 4;
    curtain(1);
}

/* --- texts between the scenes ----------------------------------------------*/

#define PAUSE 15                    /* 0x8000 turns of the original's empty loop */
#define PAUSE_LONG 22

static void message(uint16_t score, uint16_t text, uint16_t at, uint16_t text2, uint16_t at2, uint8_t steps)
{
    uint8_t mode = game.mode;

    curtain(0);
    game.mode = M_TEXT;
    say(text, at);
    if (text2)
        say(text2, at2);
    if (score)
        score_add(score);
    curtain(1);
    pause_for(steps);
    curtain(0);
    game.mode = mode;
}

static void chord_found(uint16_t score, uint8_t by_street)
{
    ++game.chords;
    message(score, 0xD8A6, 0xF584, 0, 0, PAUSE);
    if (by_street) {
        draw_place();
        curtain(1);
    }
}

static void text_screen(uint16_t map, uint16_t turns)
{
    place_set(M_TEXT, map, 0);
    draw_place();
    curtain(1);
    show();
    do {
        pause_for(2);               /* 33 ms */
        count();
        if (leaving || key_any())
            break;
    } while (--turns);
}

/* The screen on which others talk to him. */
static void bars(void)
{
    uint8_t n;

    for (n = 0; n != 3; ++n) {
        brief.bar[n] -= 2;
        if (brief.bar[n] & 0x80) {
            brief.bar[n] = rnd(count()) & 0x3F;
        }
    }
}

static void snow(void)
{
    uint8_t n;

    brief.noise = 1;
    for (n = 30; n && !leaving; --n)
        show();
    brief.noise = 0;
}

static void briefing(uint16_t text)
{
    uint8_t c, n;

    curtain(0);
    place_keep();
    place_set(M_BRIEFING, 0x63C9, 0);
    memset(brief.letters, 0x40, sizeof brief.letters);
    brief.step = 0;
    brief.open = 0;
    draw_place();
    curtain(1);
    snow();
    while (!leaving) {
        for (n = 8; n && !leaving; --n) {
            brief.step = (brief.step + 1) & 7;
            if (!brief.step)
                memmove(brief.letters, brief.letters + 1, 12);
            bars();
            if (!--brief.count) {
                brief.count = 3;
                brief.open = !(rnd(count()) & 1);
            }
            show();
        }
        c = CITY(text);
        while (c == 0xFE) {
            brief.face = CITY(text + 1) & 3;
            brief.open = 0;
            text += 2;
            c = CITY(text);
        }
        if (c & 0x80)
            break;
        brief.letters[12] = c;
        ++text;
        if (key_enter())
            break;
    }
    if (leaving)
        return;
    brief.bar[0] = brief.bar[1] = brief.bar[2] = 0;
    bars();
    memset(brief.letters, 0x40, sizeof brief.letters);
    snow();
    curtain(0);
    place_back();
}

/* --- the store -------------------------------------------------------------*/

static void store_shots(void)
{
    shot_t *s;
    uint8_t n;

    for (s = shots; s != shots + 8; ++s) {
        if (!s->owner)
            continue;
        n = (uint8_t)s->dx - 1;
        s->dx = (s->dx & 0xFF00) | n;
        if (n & 0x80)
            s->owner = 0;
    }
}

/* It lasts until 70 are hit. The original has a time for it, and never counts it down. */
static void store(void)
{
    uint8_t c;

    place_keep();
    place_set(M_STORE, 0x63C4, 8);
    cells_take();
    nothing();
    HERO.x = 0x80;
    HERO.y = 0x50;
    HERO.type = T_SIGHT;
    HERO.kind = 2;
    HERO.h = 0x10;
    HERO.pic = 0x8020;
    game.store = 1;
    game.store_chance = 4;
    things_pass();
    game.minutes = 0x0D;            /* the sight, in place of the minutes */
    game.tens = game.units = game.hits = 0;
    scene();
    curtain(1);
    do {
        c = rnd(fire());
        if (game.store_chance >= c)
            shooter_comes();
        things_pass();
        store_shots();
        show();
        if (leaving)
            return;
        enemies_hit();
        game.store_chance = game.hits + 3;
    } while (game.hits != 0x46);
    curtain(0);
    chord_found(SCORE_500, 0);
    place_back();
}

/* --- the fights ------------------------------------------------------------*/

static void body(thing_t *t, uint8_t x, uint8_t y, uint8_t y_legs)
{
    t[0].x = t[1].x = x;
    t[0].y = y;
    t[1].y = y_legs;
    t[0].kind = t[1].kind = 4;
    t[0].h = t[1].h = 0x15;
    t[2].h = 0x10;
}

static void fighters_start(void)
{
    nothing();
    body(things, 0x20, 0x6C, 0x81);
    HERO.type = T_FIGHTER;
    HERO.p[2] = 0x8B;
    HERO.p[3] = 0xAF;
    game.speed = 0;
}

static void rival(uint8_t moves)
{
    body(&RIVAL, 0xA0, 0x6C, 0x81);
    RIVAL.type = T_RIVAL;
    RIVAL.p[2] = moves;
    RIVAL.p[3] = 0xAF;
}

static void chances(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e)
{
    game.chance[0] = a;
    game.chance[1] = b;
    game.chance[2] = c;
    game.chance[3] = d;
    game.chance[4] = e;
}

static void fight(void)
{
    do {
        things_pass();
        shots_move();
        show();
        if (leaving)
            return;
        if (game.fight == 3)
            blows_last();
        else
            blows();
        if (leaving)
            return;
        rival_beaten();
        if (!HERO.kind)
            return;
    } while (RIVAL.kind);
    score_add(SCORE_FIGHT);
}

static void scrapyard(void)
{
    place_keep();
    game.fight = 1;
    fighters_start();
    place_set(M_FIGHT, 0x63CE, 0);
    draw_place();
    rival(0xBD);
    chances(0x80, 0x50, 0x00, 0x40, 0x40);
    curtain(1);
    game.staff = FULL_STAFF;
    fight();
    if (leaving)
        return;
    game.fight = 2;
    rival(0xA3);
    RIVAL.p[0] = RIVAL.p[1] = 0;
    RIVAL.p[4] = 4;
    RIVAL.p[5] = 2;
    chances(0x20, 0x64, 0x40, 0xC8, 0x20);
    game.staff = FULL_STAFF;
    fight();
    if (leaving)
        return;
    curtain(0);
    game.fight = 0;
    chord_found(SCORE_500, 0);
    place_back();
}

static void last_fight(void)
{
    place_keep();
    game.fight = 3;
    fighters_start();
    place_set(M_LAST, 0x63BF, 0);
    draw_place();
    body(&RIVAL, 0x88, 0x50, 0x7A);
    RIVAL.h = 0x2A;
    RIVAL.type = T_SKELETOR;
    things[4].h = 0x10;
    RIVAL.p[2] = 0xD3;
    RIVAL.p[3] = 0xAF;
    HERO.y = 0x5E;
    things[1].y = 0x73;
    curtain(1);
    game.staff = FULL_STAFF;
    fight();
    game.fight = 0;
    place_back();
}

/* --- the city --------------------------------------------------------------*/

static uint8_t at_door(uint8_t street)
{
    return game.street == street && game.scroll < 0x20;
}

static void city_start(void)
{
    game.store = 0;
    nothing();
    hero_in_street();
    street_mode();
    things_pass();
    scene();
    curtain(1);
}

/* Returns when Skeletor has him. */
static void city(void)
{
    game.flight = 0;
    city_start();
    for (;;) {
        if (leaving)
            return;
        street_change();
        enemies_come();
        if (game.flight)
            beams_hit();
        else {
            sword_comes();
            enemies_hit();
        }
        shots_hit(&HERO, 1);
        if (leaving)
            return;
        hero_touches();
        if (leaving)
            return;
        things_pass();
        if (leaving)
            return;
        fire();
        shots_move();
        beams_move();
        show();
        if (leaving)
            return;
        clock();
        if (leaving)
            return;
        if (game.flight && !--game.flight_left) {
            chord_found(SCORE_500, 0);
            message(0, 0xD8F4, 0xF583, 0xD907, 0xF673, PAUSE);
            return;
        }
        switch (game.stage) {
        case 0:
            if (clock_is(8, 4)) {
                briefing(0xD6D8);
                game.stage = 1;
                break;
            }
            continue;
        case 1:
            if (!clock_is(6, 3)) {
                if (!at_door(0x20))
                    continue;
                message(SCORE_PLACE, 0xD88E, 0xF581, 0, 0, PAUSE);
                scrapyard();
                if (leaving)
                    return;
            }
            briefing(0xD712);
            game.stage = 2;
            clock_set(6, 3);
            break;
        case 2:
            if (!clock_is(4, 3)) {
                if (!at_door(0x23))
                    continue;
                message(SCORE_PLACE, 0xD8B7, 0xF584, 0, 0, PAUSE);
                store();
                if (leaving)
                    return;
            }
            briefing(0xD74B);
            game.stage = 3;
            clock_set(4, 3);
            break;
        case 3:
            if (clock_is(2, 0)) {
                game.stage = 5;     /* nothing is left to do but wait for the end of the time */
                continue;
            }
            if (game.street != 0x29)    /* anywhere in that street */
                continue;
            game.stage = 4;
            game.flight = 1;
            game.flight_left = 600;
            message(SCORE_PLACE, 0xD8CB, 0xF580, 0xD8E4, 0xF644, PAUSE_LONG);
            break;
        case 4:
            if (clock_is(1, 3)) {
                curtain(0);
                return;
            }
            continue;
        default:
            continue;
        }
        if (leaving)
            return;
        city_start();
    }
}

/* --- from the title to the end ---------------------------------------------*/

static void title(void)
{
    uint8_t n, k;

    game.speed = 0;
    place_set(M_TITLE, 0x63D3, 0);
    curtain(0);
    draw_place();
    curtain(2);
    for (n = 40; n; --n) {          /* the menu falls in and bounces */
        cells_take();
        cells_show();
        show();
        game.speed += 2;
        if ((uint16_t)(game.scroll + game.speed) > 0xB0)
            game.speed = -(int16_t)(uint16_t)((int16_t)game.speed >> 1);
        game.scroll += game.speed;
    }
    nothing();
    game.scroll = 0xA8;
    cells_take();
    cells_show();
    show();
    leaving = 0;
    for (;;) {
        title_wait();
        k = key_digit();
        if (!k)
            break;
        if (k < 5)
            control = k - 1;
    }
    curtain(0);
}

static void ending(void)
{
    uint8_t k;

    briefing(0xD7D6);
    if (leaving)
        return;
    text_screen(0x63F1, 1);
    if (leaving)
        return;
    do {
        k = key_digit();
        if (k == 255)
            pause_for(0);
    } while (k != 1 && k != 2);
    leaving = L_OVER;
    if (k == 2) {
        leaving = 0;
        text_screen(0x63F4, 0x80);
        if (!leaving)
            leaving = L_OVER;
        return;
    }
    leaving = 0;
    ++game.chords;
    text_screen(0x63DD, 0x80);
    if (leaving)
        return;
    if (game.chords != 8) {
        text_screen(0x63E5, 0x80);
        if (!leaving)
            leaving = L_OVER;
        return;
    }
    text_screen(0x63E0, 0x60);
    if (leaving)
        return;
    last_fight();
    if (leaving)
        return;
    if (!HERO.kind) {
        leaving = L_OVER;
        return;
    }
    score_add(SCORE_END);
    text_screen(0x63E9, 0x400);
}

static void new_game(void)
{
    game.fight = game.flight = game.stage = game.stun = 0;
    game.minutes = 9;
    game.tens = game.units = 0;
    game.tick = 1;
    game.late = 0;
    game.sword = FULL_SWORD;
    game.staff = FULL_STAFF;
    game.lives = 4;
    ORIG(0x7722) = ORIG(0x772B) = ORIG(0x7732) = ORIG(0x773B) = 0x1D;
    game.chords = 0;
    game.street = 0;
    game.map = 0x5E00;
    game.scroll = 0x0100;
    game.speed = 0;
    memset(game.score, 0, sizeof game.score);
}

void rules_forever(void)
{
    brief.count = 1;
    brief.bar[0] = BARS(0xA749);
    brief.bar[1] = BARS(0xA74A);
    brief.bar[2] = BARS(0xA74B);
    game.chords = 8;
    for (;;) {
        leaving = 0;
        title();
        new_game();
        city();
        if (!leaving)
            ending();
        if (leaving == L_OVER) {
            leaving = 0;
            text_screen(0x63ED, 0x300);
        }
    }
}
