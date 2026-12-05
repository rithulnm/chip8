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

**Learned**
- A ROM is raw bytes: open it in binary mode and do not use `>>`.
- Hex output needs `std::hex`, `std::setw(4)` and `std::setfill('0')`,
  or 0x00E0 prints as `e0`.
- The current loop walks the ROM start to end. That is a temporary
  stand-in for the real fetch-decode-execute loop, which follows `pc`
  and jumps.

## 2026-12-03 to 05: M2 (decode, six opcodes, DXYN, module split)

**Done**
- Decode: family, X, Y, N, NN and NNN by mask and shift.
- Opcodes: 00E0, 1NNN, 6XNN, 7XNN, ANNN, DXYN.
- Split into cpu, platform and constants. No SDL in the CPU files.
- IBM logo ROM draws correctly (the v4.3 text on it is part of the ROM).

**Problems and fixes**
- Window size and draw scale were typed separately. They matched at
  10, so nothing warned me. Now both come from SCALE, WIDTH, HEIGHT.
- Test window closed by itself: pc ran off the end of a short ROM and
  execution stopped. Expected for a tiny test ROM.

**Decisions**
- DXYN: top bit of each sprite byte is the leftmost pixel. VF reset at
  the start, set only when a lit pixel is turned off. Start coordinate
  wraps. Memory check is I + N > MEMORY_SIZE because the last byte read
  is I + N - 1.

**Open (M5 quirks)**
- Sprites wrap at the screen edge; the original clipped them.