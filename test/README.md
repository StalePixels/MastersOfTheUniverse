# Tests

All of them need the original in `original/`, Python 3.9 or later and a C compiler (`cc`). Their output goes to `build/test/`.

| Test | What it checks |
|---|---|
| `rules/rules.py [PASSES [SEEDS]]` | The rules, on this computer, beside the original's own code in a small Z80 emulator (`rules/z80.h`). Both get the same keys. After each pass everything must be equal: things, shots, beams, score, clock, energy, map and random numbers. The cases start in the first street, the scrapyard, the store, the flight, the last fight, and at random places |
| `../tools/map/check.py` | Every item of the map of the original |
| `leaks.py [NEX]` | No run of 12 bytes of the original is in the NEX or in a file that git would take |
| `next/play.py [CASE ...]` | Parts of the game on the Next with keys at random, then the same keys in the rules on this computer. The state after each pass must be equal. It also shows how many pictures there were, and how many came late |
| `next/next.py PROBE [SECONDS] [key=value ...]` | One run on the Next with a probe: `look` and `tour` save pictures at the times that `at` gives, `tour` goes to any part of the game, `sound` lists what goes to the AY and the speaker |

The tests on the Next start the NEX from NextZXOS on a copy of the SD card, without sound, and read its memory through the link map. They need:

- `MOTU_HARNESS`, the folder of pinesy-harness.
- `MOTU_BUILD`, `debug` or `release`. Without it, `release`.
- `PINESY_HARNESS_IMAGES`, a folder for the copies of the SD card. Without it, `build/test/images`.
