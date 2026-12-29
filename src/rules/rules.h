/* The rules of the game. They change the state and never draw. docs/map.md has the
 * original's side of everything here. Compiles on a computer too, with -DHOST. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* --- the original's data ---------------------------------------------------
 *
 * Its maps are at their own addresses, 0x5E00 to 0x7BFF. The tables from above 0x8000 are
 * copied to where its loading screen was. Each macro takes an address of the original. */
#define TABLE_FIGHT 0x4000          /* 0xAF8B to 0xB27E */
#define TABLE_ANIM  0x4300          /* 0xC4D0 to 0xC602 */
#define TABLE_RUNS  0x4434          /* 0xC44E to 0xC455: the pictures of a runner */
#define TABLE_BARS  0x443C          /* 0xA749 to 0xA74B: where the bars of a briefing start */
#define TABLE_CITY  0x4440          /* 0xD290 to 0xD942: streets, exits, texts, sounds */
#define TABLE_WINDOWS 0x4B20        /* 0xA93F to 0xA94E */
#define TABLE_RINGS 0x4B30          /* 0xC2D3 to 0xC2F2 */
#define TABLE_SCORES 0x4B50         /* 0xC7E7 to 0xC826 */
#define TABLE_CLOCK 0x4B90          /* 0xCD47 to 0xCD7E: the parts of the digits */
#define TABLE_TUNE  0x4BD0          /* 0xDBD4 to 0xDCFF */
#ifdef HOST
extern uint8_t orig[65536];
#define ORIG(a)    orig[(uint16_t)(a)]
#define FIGHT(a)   ORIG(a)
#define ANIM(a)    ORIG(a)
#define RUNS(a)    ORIG(a)
#define BARS(a)    ORIG(a)
#define CITY(a)    ORIG(a)
#define WINDOWS(a) ORIG(a)
#define RINGS(a)   ORIG(a)
#define SCORES(a)  ORIG(a)
#else
#define ORIG(a)    (*(uint8_t *)(a))
#define FIGHT(a)   ORIG((a) - 0xAF8B + TABLE_FIGHT)
#define ANIM(a)    ORIG((a) - 0xC4D0 + TABLE_ANIM)
#define RUNS(a)    ORIG((a) - 0xC44E + TABLE_RUNS)
#define BARS(a)    ORIG((a) - 0xA749 + TABLE_BARS)
#define CITY(a)    ORIG((a) - 0xD290 + TABLE_CITY)
#define WINDOWS(a) ORIG((a) - 0xA93F + TABLE_WINDOWS)
#define RINGS(a)   ORIG((a) - 0xC2D3 + TABLE_RINGS)
#define SCORES(a)  ORIG((a) - 0xC7E7 + TABLE_SCORES)
#endif

/* --- the state -------------------------------------------------------------*/

/* A thing on the playfield. y counts from 8 lines above it. kind is its width: 2 is 16
 * pixels, 4 is 24, 0 is nothing. pic is the original's address of its picture. What p[0] to
 * p[7] are depends on the type. */
typedef struct {
    uint8_t x, y, kind, h;
    uint16_t pic;
    uint8_t flip, type;
    uint8_t p[8];
} thing_t;

enum { T_NONE, T_HERO, T_SOLDIER, T_FLYER, T_BURST, T_SIGHT, T_SHOOTER, T_RUNNER, T_FACE, T_WAIT,
       T_FIGHTER, T_RIVAL, T_MISSILE, T_SAUCER, T_SKELETOR, T_FALLING, T_SWORD };

typedef struct {
    uint8_t owner;                  /* 0 nobody, 1 an enemy, 2 the hero */
    uint16_t x, y;                  /* in 1/256 of a pixel */
    uint16_t dx, dy;
} shot_t;

typedef struct {
    uint8_t on, x, y, len, dy;
} beam_t;

#define THINGS 7
#define SHOTS  17
#define BEAMS  5
#define FULL_SWORD 0x4F             /* the energy of the hero */
#define FULL_STAFF 0x4E             /* and of a rival */

enum { M_STREET, M_FLIGHT, M_STORE, M_FIGHT, M_LAST, M_BRIEFING, M_TITLE, M_TEXT };

typedef struct {
    uint8_t mode;
    uint8_t street;                 /* which one of the 46 */
    uint16_t scroll, speed;         /* lines */
    uint16_t map;                   /* address of the row list that shows */
    uint8_t stage, flight, store, fight;
    uint16_t flight_left;
    uint8_t minutes, tens, units, colon, tick, late;
    uint8_t lives, sword, staff, chords, stun;
    uint8_t score[8];
    uint8_t drift, out_left, out_right, face, want, fired, hits, next_shot;
    uint8_t chance[5], store_chance;
    uint16_t moved;                 /* -speed of this pass */
    uint8_t row, fine;              /* the first line that shows: character row in `cells`, line */
} game_t;

typedef struct {                    /* the screen in a briefing */
    uint8_t face, open, noise, count;
    uint8_t bar[3];
    uint8_t letters[13];            /* the line of text, 12 of them seen */
    uint8_t step;                   /* pixels that it has moved, 0 to 7 */
} brief_t;

extern thing_t things[THINGS];
extern shot_t shots[SHOTS];
extern beam_t beams[BEAMS], beams_seen[BEAMS];
extern game_t game;
extern brief_t brief;
extern uint8_t keys;                /* K_ bits */
extern uint8_t control;             /* 0 keys, 1 Kempston, 2 cursor, 3 Interface 2 */
extern uint8_t leaving;             /* the game ends: L_ */
extern uint16_t rnd_seed;
extern uint32_t rnd_count;

enum { K_RIGHT = 1, K_LEFT = 2, K_DOWN = 4, K_UP = 8, K_FIRE = 16 };
enum { L_NO, L_QUIT, L_OVER };

/* --- what the rules ask of the rest ----------------------------------------*/

void pass_show(void);               /* shows this pass, for its time, then reads the keys */
void sound(uint8_t n);
enum { S_SHOT, S_ARRIVE, S_HURT, S_BURST, S_BLOW, S_STORE_SHOT, S_BEAM };
void curtain(uint8_t opens);        /* the playfield opens from its middle, or closes to it. 2: it
                                       is open at once */
void scene(void);                   /* a new street or place: takes its pictures */
void say(uint16_t text, uint16_t at);   /* a text of the original, at a place in its buffer */
void pause_for(uint8_t steps);      /* 1/50 s */
uint8_t key_enter(void);
uint8_t key_digit(void);            /* 0 to 4, or another number */
uint8_t key_any(void);
void title_wait(void);              /* the tune, until a key is down */

void rules_forever(void);

#endif
