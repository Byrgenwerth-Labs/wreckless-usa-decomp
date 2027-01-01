<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
  <img src="docs/readme/banner-light.svg" alt="Wreckless. USA, 2002. Two days older than its twin. With the share of its functions and code matched so far." width="100%">
</picture>

<div align="center">

*A byte-matching decompilation of Wreckless: The Yakuza Missions (USA)*<br>
*(PlayStation 2): C that the original compiler turns back*<br>
*into the game's own instructions, function by function.*

</div>

<div align="center">

<sub>[status](docs/status.svg) &nbsp;·&nbsp; [what the code revealed](NOTES.md) &nbsp;·&nbsp; [which C gives which code](docs/idioms.md) &nbsp;·&nbsp; [the source rules](AGENTS.md)</sub>

</div>

<br>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-how-it-works-dark.svg">
  <img src="docs/readme/heading-how-it-works-light.svg" alt="How it works" width="100%">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/how-it-works-dark.svg">
  <img src="docs/readme/how-it-works-light.svg" alt="The source in src/ is compiled again with the original compiler and options, and compared with the original, function by function." width="100%">
</picture>

A byte-matching decompilation of **Wreckless: The Yakuza Missions (USA)**, PlayStation 2, SLUS-20431, 9 September 2002. The executable has debug info in stabs, so types, names, source files and lines are the originals.

The game's own code is 43 C files of Traveller's Tales. 16 of them were built unoptimised, 27 with `-O2`. Traveller's Tales' library nu2 has types and names only; all of it has source in `named/` now, and the figures don't count it.
The [European release](https://github.com/Byrgenwerth-Labs/wreckless-europe-decomp), two days younger, is decompiled as well; its NOTES.md lists the differences.
The same studio's [The Weakest Link](https://github.com/Byrgenwerth-Labs/weakest-link-europe-decomp), a year older, is too. The two share a few functions and the library.

**Progress: finished.** All 458 functions of the game's own code (598,008 bytes) compile to the original's bytes, with all constants and variables.

NOTES.md says how the compiler was found, which odd forms the source has and why, and what isn't known.

<a id="setup"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-setup-dark.svg">
  <img src="docs/readme/heading-setup-light.svg" alt="Setup" width="100%">
</picture>

1. Put the disc's `SLUS_204.31` in `orig/`. SHA-1: `f962cecb2a5a1b13059ec02f6e983cd5b008774e`. With the European `SLES_512.02` beside it (SHA-1 `3cd1b97fa6fa64688960ad7b6a91797075eb2c62`), `near` can compare the two; nothing else needs it.
2. Get two compilers from the release "compilers" of [decompme/compilers](https://github.com/decompme/compilers) and unpack each into a folder of its own under `~/ps2-compilers` in WSL:

   | Archive | Folder | |
   |---|---|---|
   | `ee-gcc2.9-991111.tar.gz` | `ee-gcc2.9-991111b` | SN Systems' GCC, for Windows: compiler and assembler |
   | `ee-gcc2.9-991111a.tar.xz` | `ee-gcc2.9-991111a` | Sony's GCC, for Linux: only its preprocessor is used |

   **Mind the first name.** The archive doesn't have the `b`, and it unpacks its `bin`, `ee` and `lib` without a folder around them. `ee-gcc2.9-991111.tar.xz` is another compiler, Sony's for Linux. For example: `mkdir -p ~/ps2-compilers/ee-gcc2.9-991111b && tar xf ee-gcc2.9-991111.tar.gz -C ~/ps2-compilers/ee-gcc2.9-991111b`.
   Afterwards there must be `~/ps2-compilers/ee-gcc2.9-991111b/ee/bin/as.exe` and `~/ps2-compilers/ee-gcc2.9-991111a/bin/ee-gcc`.
   For another place, change "compilers" in `config/toolchain.json`, or set `HH_COMPILERS` in both Windows and WSL. The scripts are written for Windows and run the compilers in WSL, which starts SN's Windows programs as they are; plain Linux isn't tested.
3. `python tools/extract.py`, then `python tools/build.py --types`: all 3,126 layout checks must pass.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `python tools/compare.py` must say `458 of 458 functions match` and end with exit code 0, and `wsl.exe -e build/bin/rules` must report 0 [match] findings.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

<a id="working-on-a-function"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-working-dark.svg">
  <img src="docs/readme/heading-working-light.svg" alt="Working on a function" width="100%">
</picture>

```
python tools/show.py HAZE_Update                        # prototype, locals, original source lines and instructions with names
python tools/show.py code/haze.c                        # a file's variables and functions, in order
python tools/compare.py                                 # the gate: build what changed and compare everything
```

The C tools run in WSL. From PowerShell or Git Bash, put `wsl.exe -e` in front:

```
build/bin/draft LOAD_Init                               # a first draft in C, for the 16 unoptimised files only; also FILE.c, or all -o DIR
build/bin/match LOAD_Init                               # compile, compare, and show what differs by statement (-a: every instruction)
build/bin/match code/haze.c                             # one line for each function in the file
build/bin/near LOAD_Init                                # near-twins in this game, and in the releases of tools/near.conf
build/bin/rules                                         # check src/ against the source rules (exit code 1: a [match] rule is broken)
```

- To try something, copy `src/` to another folder, for example `build/try`, change it there, and use `match -s build/try NAME`.
- Below a MATCH, `structure:` means that the bytes are right but the original was written in another form. Most of these notes are about braces.
- `DECLARE` lines are about variables: size, contents, static or not. `CONSTANTS` lines, only from `compare.py`, are about the constants of a file as a whole.
- In a draft, `??` marks something it doesn't express. `bash tools/draft_measure.sh`, from Git Bash, drafts everything and prints the score: 98 of the 105 functions in the unoptimised files match untouched.
- To use another source folder: `match -s DIR`; `HH_SRC` for `near` and `rules`; `HH_SRC` and `HH_BUILD` for `compare.py`. `HH_JOBS` is the number of files that are compiled at once.

A function counts as matched when its length and every instruction are identical, every address points at the same function, variable or constant as in the original, and it declares
the same static variables. It must also pass the [match] rules (`rules`); until then it is MATCH-PENDING.

<table>
<tr>
<td>
<details>
<summary><b>The progress map</b></summary>

<img src="docs/status.svg" alt="Progress map" width="780">

<sub>Left: every function in address order; green is matched, yellow-green is open. Right: every source file, sized by its functions, filled from the bottom with its matched share. `python tools/status_chart.py` redraws it from `config/functions.csv` and `notes/open/`. `python tools/progress_report.py FILE` writes an objdiff report for [ByteMatch](https://bytematch.dev); it counts every function, the libraries included.</sub>

<!-- status:figures -->458 of 458 functions matched (100%), 598,008 of 598,008 bytes (100%).

<!-- whole:figures -->With the libraries that the program contains: 3,032 of 3,270 functions (92.72%), 1,398,476 of 1,524,680 bytes (91.72%). [ByteMatch](https://bytematch.dev/Byrgenwerth-Labs/wreckless-usa-decomp) shows these.

<!-- linked:figures -->Linked: 39 of 43 files, 532,676 of 598,008 bytes (89.08%), come out of the linker as they are in the original, with their constants and variables. [`config/linked.csv`](config/linked.csv) says why the others don't yet: a function is open, or variables stand in another order. `python tools/link.py --write` repeats it, after `tools/compare.py`. What this project doesn't have is known to the linker only by its address.

</details>
<details>
<summary><b>What is missing</b></summary>

The map and the first line of figures count the code of `src/`: 598,008 of the 1,620,120 bytes of code in the executable (37%). The rest isn't here:

| What | Functions | Bytes | |
|---|---|---|---|
| Libraries that come with the tools: Sony's, the C library, GCC's | 138 | 25,644 | part of every PS2 game |
| Without a name: the space between functions, and small pieces of the libraries |  | 6,780 |  |

The programs for the vector units, 86,496 bytes, are here: 17 files in [`vu/`](vu), in the language of Sony's assembler. `python tools/vu.py check orig/SLUS_204.31 vu` compares them with the original, and all are identical. The figures don't count them.

**Credit:** about 80 of nu2's functions were finished with C from the decompilation of *LEGO Star Wars: The Video Game*, whose engine descends from nu2. That work is by [TheCloakedCoder](https://github.com/TheCloakedCoder), who agreed to its use here.

More of the program's code is in [`named/`](named), compared by the functions' names alone, because it has no debug info or isn't the studio's: most of nu2, Traveller's Tales' library; and those parts of Sony's libraries, of the C library (newlib) and of GCC's own functions that are solved in one of these projects and have exactly the same instructions here (`named/shared/`). Of its 2,674 functions 2,574 match (800,468 bytes), with everything they refer to; 100 still differ. `python tools/named.py` compiles and compares them, and [`config/named.csv`](config/named.csv) lists each with its state. These are first versions; the names of types, members, parameters and of some files are ours. The map doesn't count them; the figures with the libraries do. newlib and GCC's library are other people's work under their own licences: `named/shared/newlib/COPYING.NEWLIB`, `named/shared/newlib/COPYING.GCC` and the heads of the files.

[`config/left_out.csv`](config/left_out.csv) names every function of it.

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

</details>
<details>
<summary><b>Compiler</b></summary>

| | |
|---|---|
| Compiler, assembler | SN Systems' `ee-gcc 2.9-ee-991111b/r4`, C, without any workaround |
| Preprocessor | that of Sony's `ee-gcc 2.9-991111a` |
| 16 files | `-O0 -g -G8`; assembler `-g -G8` |
| 27 files: coll_cus, spline, overlays, control, filter, coll_obj, tyres, camera, replay, draw, car, stealth, ingame, blur, font, over_2, shadow, yakuza, pedest, script, veh, haze, car_def, lens, rockets, effects, driver | `-O2 -g -G0` ("optimised" and "nosmall" in `config/toolchain.json`) |

NOTES.md, "The compiler", has the evidence.

</details>
<details>
<summary><b>Layout</b></summary>

| Path | |
|---|---|
| `src/code/` | the decompiled C, in the original's folder |
| `include/types.h`, `constants.h`, `functions.h`, `globals.h` | generated from the debug info; don't edit |
| `include/library.h` | the library functions that the game calls, nu2's and Sony's, and our macros. Written by hand |
| `config/` | the compiler settings, and generated lists of functions, variables and symbols |
| `tools/` | extraction, build, comparison, drafts and the rule checker. `tools/game.h` and the top of `tools/stabs.py` have what is particular to this game |
| `docs/idioms.md` | which C gives which instructions |
| `NOTES.md`, `AGENTS.md` | what is known and what isn't; the source rules |

</details>
<details>
<summary><b>Is the comparison to be trusted?</b></summary>

`build/bin/mutate` plants a mistake in the matching functions and compares again. Two rounds (`mutate -s src -n 2 -r 81`) planted 694 mistakes in the finished source (2026-12-25), and 689 of them compiled. 681 were noticed. Each of the other 8 was read, and none is a hole: they compile to the same code, and `rules` reports one of them. NOTES.md lists them.

The self-tests of the tools are in [Hard Hitter Tennis](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp), where the tools come from.

</details>
<details>
<summary><b>Not covered</b></summary>

- The game was never run for this project. What the comments say about it comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- Sony's libraries are not covered, and of nu2 only what is in `named/`. The programs of the vector units are in `vu/`, and the figures don't count them.

</details>
<details>
<summary><b>Licence</b></summary>

The project's own work is dedicated to the public domain under [CC0 1.0](LICENSE). That isn't every file: [LICENSE](LICENSE) names what it doesn't cover, among it code and libraries by others, which keep their own licences (some the GNU General Public License), the pictures of this page, and the game itself.

</details>
<details>
<summary><b>Disclaimer</b></summary>

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copy of the game. The texts that stand in its code are here, because the source doesn't match without them: names of files, cars and sounds, and messages for the developers.
They belong to their owners. This is an unofficial project, not connected with the game's developers or publisher.

Rights holders who have a concern about this repository can write to the e-mail address on
[the organization's GitHub profile](https://github.com/Byrgenwerth-Labs).

</details>
</td>
</tr>
</table>
