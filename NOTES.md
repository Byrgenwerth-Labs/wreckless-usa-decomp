# Notes

## Status, 2026-12-25

| | Functions | Bytes | Matching |
|---|---|---|---|
| the game's own code, 43 files | 458 | 598,008 | **458** |
| unoptimised, 16 files | 105 | 288,200 | 105 |
| optimised, 27 files | 353 | 309,808 | 353 |

- All 1,184 variables of the game's files (970,909 bytes) and all constants are there. A 44th file, front2.c, has only variables.
- The other 2,817 function symbols of the executable are libraries.
- `rules` has no [match] finding and 174 advisory ones: 153 of locals that the debug info doesn't have (R7, see "Names that aren't in this debug info"), 11 of odd statements (R17), 2 of single instructions (R18),
  4 of enumerations that belong to one file and that nothing in it needs (R5), and 4 of prototypes (R25). Those last ones aren't wrong: a structure passed by value arrives as an address in a register, and `rules` overlooks its record.
- Mistakes planted in the finished `src/` (`mutate -s src -n 2 -r 81`): 694 tried, 5 of them didn't compile, 681 were noticed and 8 not. Each of the 8 was read, and none is a hole:
  - EFFECTS_car_damage, twice: a number in the calculation of values that nothing reads. The compiler leaves it out.
  - SCRIPT_add_define and SCRIPT_loadscript: `2 / 0` for `1 / 0`. Only the test for the zero is left of it.
  - YAKUZA_get_spline_number: `number = 1` for `number = 0` in front of a second count that nothing reads. The original's loop has no sum either.
  - YAKUZA_collidedimsums: two `case 6:` labels of different switches exchanged, which changes nothing.
  - VEH_init_defaults: `sizeof(active_checkpoint)` for `sizeof(VEH_NCARS_MAX)`, which has the same size.
  - SPLINE_Extract_Terrain_And_Splines: an array of 71 for 70. The stack frame is rounded up to the same size; `rules` reports it, because the debug info has the size of the array.

## The July build

Some comments and notes speak of "July's build". That is a European build of the game of 25 July 2002, seven weeks older than this release. It was compiled from the same source files, all of them unoptimised, and it has debug info as well. It served as evidence for this decompilation, and **isn't part of this repository**; nothing here needs it.

- An optimised function doesn't show how its statements were written, but the unoptimised one does. So July's functions gave the first version of the 27 optimised files. What changed until September was then worked out from this release's instructions; `docs/idioms.md`, first section, lists the kinds of changes.
- It is evidence for the form of a statement and for the names of locals. It is no evidence for numbers, conditions and calls: those come from this release.
- 432 of the 458 functions exist there.

## Odd forms

Each stands only where the instructions show it. Each was taken out again by itself, with ordinary code in its place; the numbers say how many instructions then differ.

1. **`if (0) { code }`** in FRONTEND_FrontEnd, four times: the original jumps over code that nothing else reaches (its lines 334, 342, 349 and 356). Without them 61 of 8,486 instructions differ.
2. **`(VARIPTR) (void *) p`,** a cast to nu2's union of pointers, which is GNU C, for arguments such as the end of the buffer in NuGScnRead: 175 places in load.c, data.c, thread.c, car_def.c, pedest.c, spline.c, veh.c and yakuza.c. The original adds the size in one register and copies the sum to `$v0` before the call.
   A local for the union would be recorded in July's build, and there is none. With a plain pointer 574 instructions differ in car_def.c, 137 in data.c, 507 in load.c and 25 in thread.c. The 11 places in the other four files would match without the cast, but the function has one prototype.
3. **`BREAKPOINT()`** in LOAD_Load_Ingame_Specific: a `break` instruction behind the message about too many templates (8 of 2,464).
4. **`unicodename` in SAVEGAME_Init as a list of bytes,** full-width letters in Shift-JIS: the original copies all 68 bytes, and a text gives a shorter copy (18 of 273).
5. **Statements without a result** that July's build shows and that this release's bytes need: `lp = 1 / 0;` in SCRIPT_add_define, of which the test for the zero is left (8 of 35); `tmp` in SCRIPT_loadscript (24 of 101); `num_of_spline_points` in DRAW_SplineAndTerrain (without it 176 of 525 instructions differ); two empty tests of debug_menu in INGAME_InGame, of which
   only a `lui` each is left (8 and 5 of 3,776); dx to tz in EFFECTS_car_damage (22 of 237); `sort = 0;` in PEDEST_checkpeds (9 of 488). What July shows and the bytes don't need is left out.
6. **`(char *) (LOAD_RawFileOffset[n].start + (int) FE_scene_buffer)`,** 120 times in LOAD_Load_Frontend_Specific: the sum of a pointer and an int gives the other order of loads (501 of 2,416). The original may have had a macro.
7. **A member assigned to itself,** four times in main.c (`pad0->paddata = pad0->paddata;` and the like): the original loads and stores the same place (6 to 10 of 1,541 each).
8. **`PED_global_id &= 0xFFFF;`** on an unsigned short, 30 places in PEDEST_dive, PEDEST_avoidcar and PEDEST_carhit, and the same with COL_global_id in coll_obj.c. The original stores the counter a second time, on the line of the test behind it. Without the statement 123 instructions differ in each of the three, and 13 in COLL_OBJ_collide.
   `x = x` gives the same bytes; a conditional expression, an `else`, `% 65535` and `>= 0xFFFF` don't. The second store is certain, its spelling isn't.
9. **CAR_Init_A_Vehicle_Structure** (car.c): `if (i == 100) { exit(0); }`, which is never true, and a loop with `i < 0`, which has no round. They leave no instruction here, but July has the code of both, and without them 55 and 4 of 569 instructions differ.
10. **CAR_Init_Player_Car** (car_def.c): default_shunt_ability is set twice for two of the cars, and both arms of an `if (i < TAXI_R)` set it to the same value. July has the code of all three. Without the test 609 of the 12,461 instructions differ, without the first values 586. One of those two would do for the bytes, but July has both.
11. **CAR_Generate_Collisions_Forces_Between_Two_Cars** (car.c): proportion_of_force_to_car_1 is set to 2.0f for the player on foot, and both branches behind it set it again. July has the code for it, and without it 29 of 477 instructions differ here.
12. **`SIN16(angle)`, `COS16(angle)`** for the table of the sine, and **`COLOUR32(r, g, b, a)`** for colours that aren't constant, are macros of ours. The original had macros of the kind, or wrote the masks out each time: in INGAME_InGame the alpha of two texts is always 0x80 and still goes through them. With `0x80000000 | ...` in its place
    154 of the 3,776 instructions differ.
13. **`ExitHandler()`** at the end of VBlankStartHandler: `sync.l` and `ei`, which C can't give, stand on one line. The name is that of Sony's eekernel.h; that the original used it is likely.

## Names that aren't in this debug info

The compiler leaves no record of a local that it got rid of, so 153 locals of the optimised files aren't in this release's debug info. July's build records 147 of them, under the same name in the same function. The other six have names of ours: `val` in pedestrand, scriptrand and yakuzarand, after the one in SSRandFloat, and
`mins`, `secs` and `digit` in OVERLAYS_drawlargeclock, a function that July doesn't have. `rules` lists all of them as advisory (R7).

## The debug info

- **Source names.** The compiler was given preprocessed files, so the first record of each unit is a temporary name (`.i`). The real name comes from the first N_SOL record.
- **Folders.** The game was compiled in `C:\TWL_PS2\DRIVE`, with `code\`. `game_source` in `tools/game.h` and in `tools/stabs.py` takes that prefix away.
- **nu2** left the names of its functions and all of its types, because the game's files include its headers. Its prototypes aren't recorded. `include/library.h` has those that the game needs, from the registers that the calls fill. Its functions are in `named/nu2`; some of them follow the version in *LEGO Star Wars* (2005), decompiled by TheCloakedCoder with the later compiler 2.95.3, where the order of statements and the loops are the same.

## Other releases and games

- **The [European release](https://github.com/lemiur/wreckless-europe-decomp)** (SLES-51202, 11 September 2002) has the same 458 functions: 264 are identical apart from addresses, 154 are the same code with other names or constants, and 40 differ.
- **[The Weakest Link](https://github.com/lemiur/weakest-link-europe-decomp)** (2001) is the same studio's. 23 functions have the same names there, besides main. Compared with July's unoptimised code, seven have the same instructions: SS_InitObject, SS_DrawObject_NoLight, SS_CreateMaterial, SS_NuRndrRect2di, FONT_WriteStringCol, FONT_WriteStringFlash
  and FONT_WriteStringNumberFlash. They are in extra.c and font.c there, in stealth.c and font.c here.
- **The movie player** of Sony's samples, which The Weakest Link has, isn't in this game's code. SS_PlayMPEG calls nu2's.

## The compiler

**It is SN Systems' GCC, "2.9-ee-991111b/r4"**, a Windows program. Two things say so:

- The debug info of the executable has the text `GNU as v2.9-ee-991111b`, in the records of main.c. SN's `as.exe` carries that text. The assemblers of Sony's 2.9-990721, 2.9-991111, 2.9-991111-01 and 2.9-991111a don't.
- With it all 458 functions match. With Sony's 2.9-991111a 454 do, and no other release that was tried reaches more. The other four differ there in any form that was tried: the stack frame of VEH_init_prim has 176 bytes in place of 144, and in CAR_Calculate_Roof_Forces, CAR_Calculate_Car_Forces_And_Position_Wheels and
  CAR_Generate_Collisions_Forces_Between_Two_Cars addresses that are kept on the stack have each other's slots.

`tools/cc.sh` calls SN's `cc1.exe` and `as.exe` directly. The preprocessor is that of Sony's 2.9-991111a, because SN's driver doesn't find its own without help. It makes no difference: with SN's or that of Sony's 2.9-991111 all 458 match as well.

Unoptimised files show in the prologue: `move $fp,$sp` in all 105 functions of 16 files, and in none of the other 27. How many functions match with other compilers and options:

| | Untouched | Finished |
|---|---|---|
| **SN's 2.9-991111b, compiler and assembler** | **289** | **458** |
| compiler SN's 2.9-991111b, assembler 2.9-991111a | 289 | 458 |
| compiler SN's 2.9-991111b, assembler 2.9-991111 | 233 | 316 |
| compiler and assembler 2.9-991111a | 288 | 454 |
| compiler 2.9-991111, assembler 2.9-991111a | 288 | 454 |
| compiler 2.9-991111-01, assembler 2.9-991111a | 260 | 388 |
| compiler 2.9-990721, assembler 2.9-991111a | 204 | 246 |
| `-O1` in place of `-O2` | 121 | 128 |
| `-O3` in place of `-O2` | 272 | 409 |
| the optimised files with `-G8` | 193 | 234 |
| `-fno-strict-aliasing` | 254 | 371 |

"Untouched" is the source before anybody worked on it: machine drafts, and July's functions for the optimised files. "Finished" is the source as it is here. No setting gains a function that the chosen one misses. SN's package has a second assembler, Ps2EeAs.exe, which can't read the output of ten files.

- **Certain:** the compiler and the assembler; `-O0` and `-O2` for the files named in README.md; `-G8` for the unoptimised files.
- **Almost certain:** `-G0` for the 27 optimised files. None of them has a `$gp`-relative address, and none of their variables lies in .sdata or .sbss.
- **Unknown:** the setting for front2.c, which has no code.

`docs/idioms.md`, first and last section, says which C gives which instructions.

## Mistakes of the original

They are kept, and 53 places are marked: `grep -rnw "BUG:" src`. Three that matter most:

- **NuGScnRead gets an end of the buffer that lies far behind the buffer** in several places, such as the 13,478,216 bytes of the missions' buffer for the menus' 7,107,200 (load.c), so a scene that is too large would be written over other data.
- **INGAME_InGame** (ingame.c): a loop that starts 50 effects uses the counter of the loop over the cars around it. So the cars 1 to 50 are left out in that frame, and car 50 gets the pause before the next damage that is meant for the player's car.
- **SNDMAN_Update** (SND_MAN.c): `(int) SND_Rand() * 60` turns the random number into 0 before the multiplication, twice.

## Not checked

- Nothing was run. What the game does on screen comes from reading the code.
- The prototypes in `library.h` were written from knowledge of the libraries, and nu2's from the calls. A match confirms the number of parameters and their kind, not more.
- The names of the pad's buttons in `library.h` are Sony's, written from memory. The bits themselves agree with the recorded members that the code sets for them, with the pictures of the buttons, and with the texts beside those.
- Ten places in the source are marked `guess:`, in driver.c, enviro.c, ingame.c, pedest.c, savegame.c, script.c and yakuza.c.
- `match -l` lists 1,371 notes on structure in 117 functions: the recorded lines suggest another form of the source there. Most are about braces and blocks, such as `else { if` for `else if`, or an early `return`. The bytes don't decide between the forms.
- The disc's other files weren't looked at.
