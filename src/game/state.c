/* The state of the game, in main memory: every bank reads it. */
#include "rules/rules.h"

thing_t things[THINGS];
shot_t shots[SHOTS];
beam_t beams[BEAMS], beams_seen[BEAMS];
game_t game;
brief_t brief;
uint8_t keys, control, leaving;
uint16_t rnd_seed;
uint32_t rnd_count;
