# Human review: Setup stage

Date: 2026-12-23

## Progress

**10% done: 4 of 40 steps.** Stage 1 of 9 (Setup) is finished and ticked in the tracker:
https://claude.ai/artifact/M4VkA2LJ8TP6g9U8nhUmxm

| Setup step | Status |
|---|---|
| Install GCC, Clang, LLVM tools, Make, Python and Git | Done |
| Create the project folders and run `git init` | Done |
| Write the Makefile with AddressSanitizer turned on | Done |
| Write `alloc`, `freeAll` and `fail` in `util.c` | Done |

**Next step:** Lexer. Define the token types and the `Token` struct.

**Build check:** `make` builds with Clang plus AddressSanitizer and UndefinedBehaviorSanitizer, with 0 warnings. `make run` prints `minic: setup OK`.

## Tools on this PC

| Tool | Status | Version |
|---|---|---|
| Git | already installed | 2.52.0 |
| GCC (MinGW) | already installed | 6.3.0, old, has no ASan |
| Python | already installed | 3.13.2 |
| Clang / LLVM | **newly installed** | 23.1.7 |
| GNU Make | **newly installed** | 4.4.1 |
| MSVC Build Tools + Windows SDK | already installed | Clang uses them to link |

The Windows LLVM package does not include `opt`, `lli`, `llc` or `llvm-as`. You can still compile IR with `clang file.ll -o prog.exe`. You will need `opt` later, for the `mem2reg` step.

## Files made, and why each one matters

| File | Why it matters |
|---|---|
| `src/util.h` | Lists the 3 helpers that every part of the compiler uses: `alloc`, `freeAll` and `fail`. The lexer, parser and code generator all include it. |
| `src/util.c` | The code for those helpers. `alloc` returns zeroed memory and remembers every pointer it hands out. `freeAll` frees all of them in one call, so the AST and the tokens never leak memory. `fail(line, msg)` prints `error: line N: msg`, cleans up and exits. This is how every error the compiler reports gets printed. |
| `src/main.c` | **Temporary placeholder.** It only proves that the build and `util.c` work. You will replace it in the "First working program" stage with the real driver: read source, lex, parse, emit IR. |
| `Makefile` | Builds the compiler with one command. It uses Clang with sanitizers on by default, so memory bugs crash with a clear report instead of failing silently. Targets: `make`, `make run`, `make test`, `make clean`, and `make SAN=` to turn the sanitizers off. It works in Git Bash and in cmd. |
| `examples/hello.mc` | The first program in your language: `print(2 + 3 * 4);`. When the compiler works, it must print 14. |
| `README.md` | Starter project description for GitHub. You fill it in during the last stage, "Resume ready". |
| `.gitignore` | Keeps build output (`build/`, `.o`, `.exe`, `.pdb`) and editor files out of Git. |
| `tests/.gitkeep` | Empty file that lets Git keep the `tests/` folder. Your test programs and test script go there later. |
| `examples/.gitkeep` | Same, for `examples/`. |
| `build/` | Generated output: object files and `minic.exe`. Not tracked in Git, and `make clean` deletes it. |
| `humanreview.md` | This file. |

## Changes to your PC outside this folder

- Your **user** PATH (not the system PATH) now includes the LLVM bin folder, the Make bin folder and the ASan runtime folder (`C:\Program Files\LLVM\lib\clang\23\lib\windows`).
- **Open a new terminal or restart VS Code** before you run `make` yourself. PATH changes only apply to new windows.

## Not done yet

- Nothing is committed to Git yet, and no GitHub remote is set up.
