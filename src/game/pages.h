/* The RAM of the game, in 8K pages. src/spooge.h has those of the start-up.
 *
 *   10, 11     the panel: map of the tilemap at offset 0, its tiles at 0x1000
 *   18 to 23   Layer 2
 *   32 to 37   code banks rules, view, flow (banks.mk)
 *   48 to 53   the original's memory from 0x4000 on. Tables that the rules read are copied to
 *              the place of its loading screen (src/rules/rules.h)
 *   54         numbers of the blocks, and snow for the screen of the briefings
 *   55         the panel's map, and its tiles without a blade
 *   56 to 72   the blocks of the city, 1024 bytes each
 *   73 to 87   the full scenes, 192 x 152 each, one after the other
 *   88, 89     the faces, and the name for the menu
 *   90 to 93   the tiles of all that moves, 64 in a page
 *
 * In play the CPU sees: 0x0000 a page to read from, 0x2000 a page to write to, 0x4000 to
 * 0x7FFF pages 48 and 49, 0x8000 main memory, 0xC000 a code bank. All loads are done before
 * that, while NextZXOS is still in place. */
#ifndef PAGES_H
#define PAGES_H

#define BANK_RULES  16
#define BANK_VIEW   17
#define BANK_FLOW   18

#define PAGE_PANEL   10
#define PAGE_L2      18
#define PAGE_ORIG    48
#define PAGE_NUMBERS 54
#define PAGE_BOARD   55
#define PAGE_BLOCKS  56
#define PAGE_SCENES  73
#define PAGE_FACES   88
#define PAGE_TILES   90

#define KINDS_AT  0x0800            /* in PAGE_NUMBERS: block and swap of each number */
#define SNOW_AT   0x1000
#define EMPTY_AT  0x0600            /* in PAGE_BOARD: 20 tiles with no blade and no staff */
#define FULL_AT   0x0880            /* the same tiles with them */

/* The page of an address of the original, and the offset in it. */
#define ORIG_PAGE(a) ((uint8_t)(PAGE_ORIG - 2 + (uint8_t)((uint16_t)(a) >> 13)))
#define ORIG_OFS(a)  ((uint16_t)(a) & 0x1FFF)

#endif
