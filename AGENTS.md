# Source rules

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

The rules are those of the [Hard Hitter Tennis project](https://github.com/lemiur/hard-hitter-tennis-decomp/blob/main/AGENTS.md). The most important ones, and what is different here:

- **What counts:** every instruction and every address is the original's (`python tools/compare.py`), and `build/bin/rules` has no [match] finding. All 458 functions
  fulfil that. One that doesn't may not stand in `src/`.
- **Names** are the recorded ones, odd spellings included. The optimised files' debug info leaves out locals that the compiler merged or removed; NOTES.md says where their names come from. The debug info also has the game's enumerations
  (`include/constants.h`): use their constants where the type is the enumeration, or where the number clearly is one of them, and only in files whose debug info has them. Other numbers stay numbers, unless a hardware manual names them.
- **Numbers:** angles have 0x10000 to the circle, and its parts are hexadecimal (0x8000, 0x4000), also where the variable is a float. Colours, masks and flags are hexadecimal. The buttons in paddata and paddata_db have the names of Sony's libpad.h (library.h).
- **Generated files:** `include/types.h`, `constants.h`, `functions.h`, `globals.h` and the lists in `config/`. Change `tools/extract.py`, not the files.
- **The compiler:** SN Systems' 2.9-991111b for every file, without any workaround: `-O0 -G8` for 16 files, `-O2 -G0` for 27. Compile only through `tools/build.py`, `tools/compare.py` or
  `match`: they apply the settings of `config/toolchain.json`. NOTES.md has the evidence.
- **nu2** has no prototypes in the debug info. Those in `include/library.h` come from the calls; add what is missing the same way. A line of that file ends with the semicolon: the draft tool overlooks a prototype with a comment behind it.
  In `NuErrorProlog(file, line)("text")` the file and the line are the original's own.
- **Drafts** (`build/bin/draft NAME`) are a start, not a finished function: read them against `show.py NAME`, and settle every `??` and every `structure:` note. There are none for the optimised files.
- **Macros of our own** are in `include/library.h`, marked as ours, and used only where compiling confirms them: MIN, MAX, SIGN, ABS, DEG2RAD, RAD2DEG, SIN16 and COS16 for the sine table, COLOUR32 for colours that aren't constant, and BREAKPOINT.
- **Empty tests (R17).** At `-O0` this compiler keeps an empty `if`, so the instructions prove it. `rules` accepts it where the function matches, and asks for the comment `// nothing under this test in the release` in the braces.
  In the optimised files a match proves nothing of the kind, and `rules` rejects an empty `if` whose test left no instructions.
- **Odd forms** stand only where the original's code shows them, and a comment never excuses one. NOTES.md, "Odd forms", has the evidence for each. The rules they touch:
  - R17: `if (0) { code }` in FRONTEND_FrontEnd; statements without a result; members assigned to themselves in main; the second store of a counter, `&= 0xFFFF`.
  - the cast to VARIPTR for arguments of nu2's functions, and the sum of an offset and FE_scene_buffer.
  - an earlier build of the same files is evidence for the form of a statement, but only this release's instructions say that it stands here.
- **`volatile` (R17):** nowhere in this game. A global or a member would need a `// volatile: <evidence>` note and an entry in `tools/extract.py`. A `volatile` local is never allowed.
- **`do { } while (0)` outside a macro (R17):** nowhere in this game. `is_once_loop` in `tools/rules.c` would have the list.
- **Unused locals (R17)** are allowed when `show.py` lists them; say so in a comment. `is_dead_local` in `tools/rules.c` lists three that are set, never read and not recorded.
- **Inline assembly (R18):** only where the original has instructions that C can't give (`sync.l`, `ei`, `break`), through the macros of `include/library.h`. No function has a block of its own.
- **Texts:** the game's are cp932 (Shift-JIS); only the full-width name in SAVEGAME_Init needs it. `src/` is UTF-8, and the build converts it.
- **Layout:** four spaces, the function's brace on its own line, other braces on the same line, always braced. The original's layout is unknown.
- **C dialect:** gnu89, declarations at the top of a block.
- **Tools:** new ones in C. `tools/stabs.py` and `tools/statics.h` both read the debug info: change both. `tools/` comes from the Hard Hitter and Go Go Golf projects, so parts of it speak of those games.
