# CHIP-8 devlog

## 2026-11-14: Setup and M0

**Done**
- Installed and checked the toolchain (g++, CMake, Ninja, gdb, Git).
- Created the repo, pushed to GitHub over SSH.
- Got CMake building and F5 debugging working in VS Code.
- M0: SDL window with the 64x32 display drawn at 10x scale.

**Problems and fixes**
- Link error `undefined reference to WinMain`. SDL renames `main` to
  `SDL_main`, and the `SDL2main` library supplies the real Windows entry
  point. Fix: link `SDL2::SDL2main` before `SDL2::SDL2`.
- `SDL_LoadBMP` failed with "Parameter 'src' is invalid". The file was
  not found because the program looks in the working directory, not next
  to the source file.

**Learned**
- The game loop shape: handle events, update, draw, present.
- Drawing belongs in the outer loop, not inside the event loop.

## 2026-12-02: M1 (load ROM, fetch, build opcode)

**Done**
- Added `memory[4096]` (zero-initialised) and `pc` starting at 0x200.
- Loaded the ROM in binary mode into `memory[0x200]`, reading at most
  `4096 - 0x200` bytes, and counted the bytes actually read.
- Built the opcode from two bytes:
  `(memory[pc] << 8) | memory[pc + 1]`. The byte at the lower address is
  the high byte.
- Printed each PC and opcode in 4-digit hex. The first opcode matched the
  first two bytes of the ROM in a hex viewer.

**Decisions**
- ROM goes at 0x200, not 0: that is where CHIP-8 programs expect to
  start.
- Bounds: the fetch reads `pc` and `pc + 1`, so the last safe `pc` is
  4094.

**Problems and fixes**
- First version had the fetch inside the frame loop, so `pc` ran off the
  end of memory in about 30 seconds (1792 fetches at 60 per second).
  - Rejected `pc % 4096`: wraps into 0x000, where the font data will
    live, so the emulator would execute font bytes.
  - Rejected resetting `pc` to 0x200: silently restarts the ROM and
    hides the bug.
  - Chosen: halt and print the PC, so a runaway `pc` is visible.
- `opcode` was declared inside the `else` block, so it was built and
  never used. Moved the declaration out.
- Mistake: I rejected ROMs with an odd byte count, believing ROMs are
  always even. Wrong: a ROM can contain sprite data of any length. The
  in-loop incomplete-instruction check already covers a lone last byte,
  so the upfront `% 2` check is redundant.
- Known issue, not fixed yet: `std::hex` and `std::uppercase` are sticky,
  so every number printed after the opcode loop is hex. The "Incomplete
  instruction" message prints `pc` in hex with no `0x`, which reads like
  a decimal. Harmless for M1, but fix it before relying on that message.

**Learned**
- A ROM is raw bytes: open it in binary mode and do not use `>>`.
- Hex output needs `std::hex`, `std::setw(4)` and `std::setfill('0')`,
  or 0x00E0 prints as `e0`.
- The current loop walks the ROM start to end. That is a temporary
  stand-in for the real fetch-decode-execute loop, which follows `pc`
  and jumps.

**Next**
- Fix the sticky hex output (print `std::dec` again, or use `0x`).
- Take the ROM path from `argv` instead of hardcoding it.
- M2.