# The original

Masters of the Universe: The Movie, by Gremlin Graphics, for the 48K Spectrum, from a +3 disk image of 174848 bytes. All addresses are those of the running game. `tools/map/map.json` lists every item with its place in the file, `tools/map/items.py` writes that list, and `tools/map/check.py` decodes it.

## From the disk to memory

The boot sector is on track 0. It puts tracks 1 to 12 at 0x4000 to 0xFFFF, one after the other, 8 sectors of 512 bytes each, in the order of their ids 0x11 to 0x18. The order in the file differs from track to track. Nothing is packed or changed. The game starts at 0xA100 with the stack at 0. Bytes of 0xE5 are empty parts of the disk.

| Address | What |
|---|---|
| 0x4000 | the loading screen. Its left 64 columns and lower 40 lines are the panel of the game |
| 0x5B00 | the characters around the playfield, 24 rows of 24. The game makes them |
| 0x5E00 | row lists of the streets and places |
| 0x6400 | blocks: 16 characters each, 4 down, then the next 4 to the right |
| 0x7400 | rows: 8 bytes each, of which 6 are block numbers |
| 0x7C00 | pictures with masks |
| 0xA100 | code and tables |
| 0xDD00 | each byte with its bits in reverse order. The game makes it |
| 0xDE00, 0xE200, 0xE600 | characters for texts and some places; 4 faces of 256 bytes; characters for the city |
| 0xEE00 | the buffer that the game draws in, 24 bytes to a line. Line 8 is the first that shows |

## Places

The playfield is 192 x 152 pixels, at 64, 0 of the screen. A place is a column of rows of 32 lines. Only the vertical scroll moves. Character 0 is empty. A character from 0x01 to 0x67 stops people. 0x68 and up are only seen. 0x65 to 0x67 are a note, a chord to find.

There are 46 streets. For street n: its row list at 0xD348 + 2n, its colour at 0xD290 + n, its exits by the pointer at 0xD2BE + 2n, and its swap at 0xD31A + n. A swap exchanges characters of the city set, by the code at 0xD1C9, so that streets have other bricks, kerbs and roofs.

He leaves a street at its left or right side. The exit is entry (scroll + 30) / 160 of the list, on both sides the same: the next street, and a part of it. The scroll there is 30 + 160 x part. Even streets run one way in the city and odd ones the other, and the compass shows which.

## Pictures

16 pixels wide: for each line right and left byte of the mask, then right and left byte of the pixels. 24 wide: that for the middle and right bytes, then mask and pixels of the left byte. A set mask bit keeps what is behind. A fighter is two pictures of 24 x 21, and a third of 16 x 16 for a fist or foot that is out.

## Time

One pass is one turn of the main loop. The time comes from the work in it, most of all from drawing the playfield.

| Part | A pass takes |
|---|---|
| streets | 88 ms |
| flight | 95 ms |
| store | 86 ms |
| scrapyard | 83 ms |
| last fight | 77 ms |
| briefing | 26 ms |
| menu while it falls | 62 ms |

The curtain opens from the middle line, or closes to it, in 0.29 s. The clock goes down by 1 after 20 passes, from 9:00.

## Random numbers

State: s, 16 bits at 0xA2B4, and a count c, 32 bits at 0xA2B6. A call: s = s + low half of c + 13; then s = s + high half of c + the carry of that last sum. The new low byte of s is the XOR of the accumulator at the call, both bytes of s and both bytes of the high half of c. It is the result. Then c goes up by 1. c also goes up by 1 at the end of each pass. Both start at 0 and are never set again. The accumulator at each call is an argument in `src/rules/rules.c`.

## Controls

Z left, X right, O up, K down, SPACE or 0 fire. Kempston. Cursor keys with 0. Interface 2 with 6, 7, 8, 9, 0. H holds the game, Q ends it, ENTER skips a briefing. He reads the keys once at the end of each pass.

## The game

He has 4 more lives, and a sword with 79 of energy. When it is gone he loses a life and the sword is whole again. Without a life the game is over, and so it is when the clock ends.

| Stage | Until | Then |
|---|---|---|
| 0 | the clock is at 8:40 | first briefing |
| 1 | he is in the first 32 lines of street 32 | +5000, two fights, a chord, second briefing, clock at 6:30 |
| 1 | the clock is at 6:30 | second briefing, no chord |
| 2 | he is in the first 32 lines of street 35 | +5000, the store, a chord, third briefing, clock at 4:30 |
| 2 | the clock is at 4:30 | third briefing, no chord |
| 3 | he is in street 41 | +5000, the flight for 600 passes, a chord |
| 3 | the clock is at 2:00 | nothing more can happen before the end of the time |
| flight | the clock is at 1:30 | the same end, without the chord |

Four more chords are notes in streets 9, 21, 33 and 42, for 500 points each. After the flight Skeletor asks him to give up. If he fights, the game is over. If he comes quietly he gets one more chord. With all 8 there is the last fight. After it comes +100000 and the end.

### Streets

He walks 4 pixels in a pass. Left and right move him, and up and down move the street. He turns by an eighth of a circle in each pass, the short way. He fires once for each press, 8 pixels in a pass, in the direction that he looks. When he is hit he loses 2 and stands still for a pass. When he touches somebody he loses 2 and stands for 2.

In each pass, with 16 of 256: before 6 minutes are left, with 96 of 256, a saucer comes. Otherwise four soldiers come around him in one of 4 patterns, or with 5 of 256 one at a random place. Soldiers stand. They go after 48 passes, and shoot at once and then after 4 x (15 - minutes) + 0 to 7 passes. A saucer follows him from side to side at up to 8 pixels, and swings around line 80. With 1 of 256, while the street moves, a sword comes in from that side. It makes his own whole.

A shot at him flies for his place, as many pixels in a pass as the distance has after it is halved until both parts are under 8. Four pieces fly from everybody that he hits. Each hit is worth 50.

### Flight

The disk speeds up by 2 in each pass, to 16, and slows by 1. It bounces off the sides and off the ends of the street, at scroll 0 and 0x73A. With 64 of 256 a flyer comes. A beam is 20 lines long and flies 16 lines in a pass.

### Store

The sight starts at 4 pixels in a pass and goes to 8. A shot stays for 6 passes. With (hits + 4) of 256 somebody comes: in one of 7 windows, or as a runner in front. He in the window comes up in 8 passes, waits 10 to 41, and shoots for 1 of energy. It ends at 70 hits.

### Fights

A move has a number and a time, and does its work when 4 passes of it are left. A fist takes 3 from the staff of the other one for 500, a foot 2 for 1000. A blow takes 2 from him. A knife takes 3, and he can duck it. When they walk into each other both go back. The first rival has a third blow, and the second one throws knives. The chances of what a rival does are in `chances` in the rules. A fight that is won is worth 10000.

Nothing hurts Skeletor. He loses when he is driven to column 0x98, where the platform ends. He throws fire for 4.

## Faults that a player can see

- When a soldier shoots and he is 128 pixels away or more, the shot that was in that slot before goes on from its last place.
- The store has a time in its code, and never counts it down.
- After 2:00 with no disk there is nothing to do until the clock ends.
- The two sides of a street have the same exit.

The original forgets to put exchanged characters back when a game ends in a street that has a swap, so its next game has wrong bricks. Our streets are painted blocks, and do not have this fault.

## Sound

The speaker plays all of it. A sound is a row of waves. Each wave is off for 13d + 17 T-states and on for 13d + 61, with d = 256 for 0, and d changes after each. The numbers are in the code from 0xD919 on, 6 bytes a sound: count at +1, first d at +3, and a jump at +4 to one of three ways: d - 1 (0xD94A), d + 1 (0xD952), d turned left by 2 bits (0xD95A).

| Sound | When |
|---|---|
| 0xD919 | he fires |
| 0xD91F | soldiers come |
| 0xD925 | he is hit |
| 0xD92B | somebody bursts |
| 0xD931 | a blow, or a fall |
| 0xD937 | he fires in the store |
| 0xD93D | he fires in the flight |

The game stops while a sound plays, for 20 ms at most.

The tune is in the menu only. At 0xDBD8 there are two parts of 4 bytes: offset from 0xDBE0, notes, and times. A note has 3 bytes: a, b and a noise. A loop of 108 T-states runs 3500 times. Three counters in it start at a, b and b + 1, and each gives a pulse when it comes to 0, which takes 257 T-states more, 261 for the third. Noise 1 is from the refresh register and 2 from the ROM, for 15 ms in front of the note.
