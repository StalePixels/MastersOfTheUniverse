# MastersOfTheUniverse

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/MastersOfTheUniverse.nex`. `make release` builds `build/release/MastersOfTheUniverse.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

`docs/map.md` has the original's data and rules. Read it before you change `src/rules/`.

| Path | What it is |
|---|---|
| `src/game/` | main memory: the state (`state.c`), time, speaker and keys (`machine.c`, `sound.asm`), the tune (`tune.c`), the ways to the banks (`ways.c`) |
| `src/rules/` | bank `rules`, 16: the rules, and the order of the whole game. They change the state and never draw |
| `src/view/` | bank `view`, 17: playfield (`place.c`), sprites (`things.c`), panel (`panel.c`), letters (`text.c`), briefings (`brief.c`). It reads the state and never changes it |
| `src/flow/` | bank `flow`, 18: the loads, once at the start |
| `data/game.bin` | our masks, palettes and tables, after the program in the NEX. `tools/pack_data.py` writes it, `src/game/data.h` and `src/game/figures.h` |
| `tools/art/` | the programs that paint: figures, streets, scenes, panel, loading screen |
| `tools/map/` | the map of the original, and tools that read it |

`src/game/pages.h` has the plan of the RAM. Everything loads before the menu, so nothing reads the card later, and the game uses the memory of NextZXOS.

**A pass** is one turn of the original's main loop. The rules run as one long program, `rules_forever`. Where the original copies its buffer to the screen they call `pass_show`, which shows pictures for as long as the pass takes in the original (`lengths` in `machine.c`), and then reads the keys. Each picture has everything between its last place and its new one. The interrupt counts time in 1/300 s, so 60 Hz has the same speed.

**The playfield** is on Layer 2, inside a clip window. A street is painted from blocks of 32 x 32 pixels. Line m of a street is at line m modulo 192, so a move paints only the lines that come in, and the scroll register does the rest. The curtain is the clip window. The menu is one picture that the scroll register moves.

**The panel** is on the tilemap, with 15 colours for each tile. The sword and the staff have tiles of their own, and one line of them changes at a time.

**Sprites** have 4-bit tiles. The pictures of a scene are all in pattern RAM at one time: `WHEN` in `tools/pack_data.py` has the sets. A set has room for 128 tiles with the 7 patterns of `things.c`.

**Our pictures** are stored as the difference from the original's: a pixel XOR 0 or 255 for its bit, and for sprites a half byte XOR 0 for nothing, 1 for dark and 2 for light.

**Sound.** `sound` turns a sound of the original into a row of times, and the CTC's interrupt changes the speaker after each. The tune takes a step in each 1/50 s.

### Rules for a change

- A change in `src/rules/` must stay equal to the original: run `test/rules/rules.py`.
- `rules.c` and `state.c` also compile on a computer with `-DHOST`. Keep the Next out of them.
- The order in which the rules ask for `rnd`, and the number that they give it, are part of the game.
- Faults of the original that a player can see stay, with a comment.
- Only main memory names a function of a bank.
- After a change in `tools/art/`, run `tools/pack_data.py`. After one in `loading.py` or `panel.py`, also run `loading.py`, and then `tools/masks.py palette loading art/loading/screen.png` and `tools/masks.py make loading`.
- zsdcc and z80asm have faults that the code goes around. `grep -rn 'WORKAROUND(' src` finds the places, each with its reason.
- `make` does not compare the pages of the banks with `src/game/pages.h`. Do it yourself.
