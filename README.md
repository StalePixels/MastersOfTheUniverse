# Masters of the Universe

The 1987 Spectrum game by Gremlin Graphics, enhanced for the ZX Spectrum Next with [SPO/OGE](https://github.com/StalePixels/SPOOGE). He-Man walks the city, finds the chords that open the way to Eternia, and meets Skeletor.

<img src="docs/screenshots/skeletor.png" width="256" height="192" alt="He-Man and Skeletor in front of the throne, with a ball of fire between them"> <img src="docs/screenshots/park.png" width="256" height="192" alt="Four troopers shoot at He-Man in the park"> <img src="docs/screenshots/scrapyard.png" width="256" height="192" alt="He-Man kicks at his rival in the scrapyard at night">

## Get the game

The game is on SPUN, the Next's package manager: [Masters of the Universe Enhancer](https://spun.nextbestnetwork.com/catalogue/g52pmq). On a Next with SPUN:

```
.spun get g52pmq
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/g52pmq/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/masters_of_the_universe](https://www.stalepixels.com/dev/spooge/masters_of_the_universe/).

## What is new

It plays the same game by the same rules, with these differences:

- 256 colours: the streets, the scrapyard, the store, the throne room, the faces and the loading screen are painted again. Each district has its own colour, as before.
- Every figure is a hardware sprite with its own colours.
- Everything moves on each frame, at 50 or 60 Hz. The original shows about 11 pictures in a second.
- The game does not stop for its sounds, and the tune in the menu is on the AY chips.

## What you need

- A ZX Spectrum Next, or an emulator of one.
- The original game: `Masters Of The Universe - The Movie.dsk`, 174848 bytes. The program reads the graphics, maps, texts and tune from it, and does nothing without it.

Put `MastersOfTheUniverse.nex` in a folder on the SD card and start it. When the original is not beside it, a Next with WiFi downloads it from the NextBestNetwork.

## Controls

| | Left | Right | Up | Down | Fire |
|---|---|---|---|---|---|
| 1 Keyboard | Z | X | O | K | SPACE or 0 |
| 2 Kempston | joystick | | | | |
| 3 Cursor | 5 | 8 | 7 | 6 | 0 |
| 4 Interface 2 | 6 | 7 | 9 | 8 | 0 |

In the menu, 0 starts the game and 1 to 4 choose the controls. H holds the game, Q ends it, and ENTER skips a message.

In a fight, up is the fist, fire is the foot, and down ducks.

## How to play

You have until the clock is at 0:00, a sword that shows your energy, and four more lives. Follow the messages: a chord waits for you in the scrapyard, one in Charlie's, and one where the disk is. Others are notes that lie in the streets. You need all of them to meet Skeletor.

## Build it

You need git, GNU make, Python 3.9 or later, and Docker with the image `z88dk/z88dk:latest`.

```
git clone --recursive https://github.com/StalePixels/MastersOfTheUniverse.git
cd MastersOfTheUniverse
make release
```

The NEX is `build/release/MastersOfTheUniverse.nex`. The build does not need the original.

The original game belongs to its owners, and nothing of it is in this repository.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
