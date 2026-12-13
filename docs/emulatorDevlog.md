# CHIP-8 devlog

## 2026-11-14: Setup and M0

**Done**
- Installed and checked the toolchain (g++, CMake, Ninja, gdb, Git).
- Created the repo and pushed to GitHub over SSH.
- Got CMake building and F5 debugging working in VS Code.
- M0: SDL window with the 64x32 display drawn at 10x scale.

**Problems and fixes**
- Link error `undefined reference to WinMain`. SDL renames `main` to `SDL_main`, and the `SDL2main` library supplies the real Windows entry point. Fix: link `SDL2::SDL2main` before `SDL2::SDL2`.
- `SDL_LoadBMP` failed with "Parameter 'src' is invalid". The file was not found because the program looks in the working directory, not next to the source file.

**Learned**
- The game loop shape: handle events, update, draw, present.
- Drawing belongs in the outer loop, not inside the event loop.

## 2026-12-02: M1 (load ROM, fetch, build opcode)

**Done**
- Added `memory[4096]` (zero-initialised) and `pc` starting at 0x200.
- Loaded the ROM in binary mode into `memory[0x200]`, reading at most `4096 - 0x200` bytes, and counted the bytes actually read.
- Built the opcode from two bytes:
  `(memory[pc] << 8) | memory[pc + 1]`. The byte at the lower address is the high byte.
- Printed each PC and opcode in 4-digit hex. The first opcode matched the first two bytes of the ROM in a hex viewer.

**Decisions**
- ROM goes at 0x200, not 0: that is where CHIP-8 programs expect to start.
- Bounds: the fetch reads `pc` and `pc + 1`, so the last safe `pc` is 4094.

**Problems and fixes**
- First version had the fetch inside the frame loop, so `pc` ran off the end of memory in about 30 seconds (1792 fetches at 60 per second).
  - Rejected `pc % 4096`: wraps into 0x000, where the font data will live, so the emulator would execute font bytes.
  - Rejected resetting `pc` to 0x200: silently restarts the ROM and hides the bug.
  - Chosen: halt and print the PC, so a runaway `pc` is visible.
- `opcode` was declared inside the `else` block, so it was built and never used. Moved the declaration out.
- Mistake: I rejected ROMs with an odd byte count, believing ROMs are always even. Wrong: a ROM can contain sprite data of any length. The incomplete-instruction check already covers a lone last byte, so the upfront `% 2` check is redundant.

**Learned**
- A ROM is raw bytes: open it in binary mode and do not use `>>`.
- Hex output needs `std::hex`, `std::setw(4)` and `std::setfill('0')`, or 0x00E0 prints as `e0`.
- The current loop walks the ROM start to end. That is a temporary stand-in for the real fetch-decode-execute loop, which follows `pc` and jumps.

## 2026-12-03 to 05: M2 (decode, six opcodes, DXYN, module split)

**Done**
- Decode: family, X, Y, N, NN and NNN by mask and shift.
- Opcodes: 00E0, 1NNN, 6XNN, 7XNN, ANNN, DXYN.
- Split into CPU, platform and constants. No SDL in the CPU files.
- IBM logo ROM draws correctly (the v4.3 text on it is part of the ROM).

**Problems and fixes**
- Window size and draw scale were typed separately. They matched at 10, so nothing warned me. Now both come from SCALE, WIDTH and HEIGHT.
- Test window closed by itself: PC ran off the end of a short ROM and execution stopped. Expected for a tiny test ROM.

**Decisions**
- DXYN: top bit of each sprite byte is the leftmost pixel. VF reset at the start, set only when a lit pixel is turned off. Start coordinate wraps.
- Memory check is `I + N > MEMORY_SIZE` because the last byte read is `I + N - 1`.

## 2026-12-05 to 06: M3 (remaining opcodes and unit tests)

**Done**
- Added 2NNN/00EE (stack), 3XNN/4XNN/5XY0/9XY0 (skips), the 8XY group (0 to 7 and E), BNNN and CXNN.
- Added a stack, `sp` and a random number generator to the CPU.
- Added unit tests in `tests/test_cpu.cpp` using `check` and `loadInstruction` helpers, with a fresh CPU per test.
- Expanded tests to cover jumps, calls, returns, skips, arithmetic, logical operations, shifts, carry, borrow and edge cases involving VF.
- `main` prints the PC and last opcode when the CPU stops.

**Decisions**
- 8XY6 and 8XYE shift VX in place in the CHIP-48-style configuration; the CHIP-8 compatibility setting can copy VY into VX before shifting.
- 8XY1, 8XY2 and 8XY3 can reset VF depending on the selected compatibility setting.
- BNNN follows the selected jump quirk:
  - CHIP-8: `PC = V0 + NNN`.
  - CHIP-48: `PC = VX + NNN`.
- In 8XY4, 8XY5, 8XY7 and the shifts, VF is written after the result, so the case where X is VF itself works.
- 2NNN pushes PC after it has advanced by 2, so 00EE returns to the next instruction.
- Unsupported opcodes stop execution instead of being silently ignored.
- Legacy 0NNN SYS instructions are not implemented.

**Problems and fixes**
- `init` lost its `return 1;` in `main`, so a failed init would carry on with a null window. Fixed. It compiled, so nothing warned me.
- The window closed with no explanation when the CPU stopped. Added a stop message in `main`, not in the CPU, since the CPU must not print.

**Learned**
- Unit tests can call `executeInstruction` directly because the CPU has no SDL in it. Set `romEnd` or it thinks the program is empty.
- An uninitialised struct member holds junk. `{}` or `= value` fixes it.
- Testing edge cases matters, especially when the destination register is VF itself.

## 2026-12-06: M4 (timers, keypad, font and memory instructions)

**Done**
- Added delay and sound timers, with `tickTimers()` decrementing them.
- Implemented FX07, FX15 and FX18 for reading and setting timers.
- Added a 16-key CHIP-8 keypad state to the CPU.
- Mapped the physical keyboard to the CHIP-8 hexadecimal keypad.
- Implemented EX9E and EXA1 for skipping based on key state.
- Implemented FX0A to wait for a new keypress and store the key in VX.
- Added the standard hexadecimal font (0-F) to memory starting at FONT_START (0x050).
- Implemented FX29 to set I to the selected character's font address.
- Implemented FX33 for binary-coded decimal conversion.
- Implemented FX55 and FX65 for storing and loading registers in memory.
- Added a CPU constructor to initialise the font in memory.
- Added unit tests for FX0A, FX29, FX33, FX55, FX65 and font initialisation. All tests passed.

**Decisions**
- Kept held-key state (`keys`) separate from new keypress events (`keyPressed`). This allows EX9E/EXA1 to check whether a key is held, while FX0A waits for a new press.
- FX0A pauses instruction execution without stopping event handling, rendering or timer updates. It waits for a keypress and release before storing the key in VX.
- FX55 and FX65 use the selected compatibility setting for whether I increments after the operation.
- FX29 uses five bytes per font character.

**Problems and fixes**
- FX0A initially needed careful handling so the CPU would not keep executing instructions while waiting for a key.
- Separated keydown events from held-key state to avoid treating a continuously held key as repeated new presses.

## 2026-12-06: Timendus compatibility testing

**Done**
- Ran the Timendus CHIP-8 test ROMs:
  - IBM Logo
  - Corax+ Opcode
  - Flags
  - Quirks
  - Keypad
  - Sound
- All six tests passed.

**Learned**
- Passing individual unit tests is not enough to establish emulator compatibility. External test ROMs exercise multiple instructions and systems together.
- Passing the selected Timendus tests gives confidence in the current opcode implementation, flags, selected quirks, keypad behaviour and sound implementation.

## 2026-12-06 to 07: M5 (compatibility quirks and runtime controls)

**Done**
- Added configurable compatibility quirks:
  - Shift behaviour (VX or VY).
  - Load/store behaviour for I.
  - Sprite clipping versus wrapping.
  - Jump behaviour (V0 or VX).
  - Whether logic operations reset VF.
  - Display-wait behaviour for DXYN.
- Implemented the CHIP-48-style jump behaviour as VX + NN.
- Added the option for shifts to use VY before storing the result in VX.
- Added the CHIP-8 display-wait behaviour, synchronizing drawing with the 60 Hz timer tick.
- Added pause/resume using P.
- Added instruction speed controls using `=` and `-`, with a range of 60 to 6000 instructions per second.
- Added reset using Backspace.
- Reset clears CPU/game state and reloads the ROM while preserving runtime settings and compatibility configuration.

**Audio**
- Added SDL2 audio output without requiring SDL2_mixer.
- Generated a 440 Hz square-wave buzzer using SDL's audio callback.
- Connected audio playback to the CHIP-8 sound timer.
- Sound starts while the sound timer is active and stops when it reaches zero.
- Verified the audio implementation using the Timendus sound test.
- Audio works correctly.

**Milestone result**
- M5 complete. The core CHIP-8 emulator implementation and runtime controls are working.
- The emulator now supports CPU execution, graphics, keyboard input, timers, sound and compatibility quirks.

## 2026-12-07: M6 (usability, game testing and fault handling)

**Done**
- Added command-line ROM loading, removing the need for a hardcoded ROM filename.
- Added command-line compatibility preset selection.
- Added named presets: CHIP-8, CHIP-48/SCHIP and custom.
- Set CHIP-48 as the default preset and made the default `Quirks` values match it.
- Added support for loading and playing separate ROMs from the command line.
- Tested the emulator with real CHIP-8 games:
  - Pong
  - Space Invaders
  - Tetris
  - Breakout
- All four games ran successfully.
- Designed and implemented a custom PELIT boot splash screen.
- Added a consistent visual theme using an Obsidian and electric-violet palette.
- Added CPU fault detection for:
  - Stack overflow.
  - Stack underflow.
  - PC out of range.
  - Unknown opcodes.
  - Memory out of range.
- Added defined handling for compatibility edge cases:
  - Ignore unsupported legacy 0NNN SYS instructions.
  - Use the low nibble of VX for keypad instructions and FX29 font selection.
- Added a dedicated CPU fault screen.
- CPU execution stops on a fault while the SDL window remains open.
- The display remains frozen, audio stops, and the fault reason is shown.
- Backspace resets the CPU and reloads the current ROM.
- Added ROM size validation to reject ROMs that cannot fit in available memory.
- Added PC validation before instruction fetch.
- Added keyboard-state synchronization after reset so held physical keys and emulator key state remain consistent.
- Added DXYN display-wait handling so the CHIP-8 preset waits for a drawing opportunity instead of repeatedly executing a draw instruction.
- Tested the fault conditions individually. All remaining fault tests passed.

**Decisions**
- CHIP-48 is the default preset because it provides the selected behaviour for the current game collection.
- `schip` is an alias for the CHIP-48 preset; this does not imply full Super-CHIP support.
- CPU faults are represented in the CPU state rather than printed or handled directly inside the CPU implementation.
- A CPU fault must not terminate the SDL application. The emulator keeps the window alive so the fault can be inspected.
- Reset reloads the same ROM. It resets the machine state but does not repair an invalid ROM.
- Keyboard held-state and new keypress events remain separate, including after reset.

**Problems and fixes**
- The original stop behaviour closed the SDL window immediately after a CPU fault. Changed the execution loop so CPU execution halts independently of the application event loop.
- Resetting a faulty ROM causes the same fault again. This is expected because the ROM itself has not changed.
- Resetting while a physical key was held could leave the emulator's logical key state out of sync. Added keyboard-state synchronization after reset.

**Milestone result**
- M6 complete. ROM loading, preset selection, real-game testing, the custom boot screen, CPU fault handling and final runtime edge-case fixes are implemented and tested.
- PELIT is now a fully playable CHIP-8 emulator with runtime controls and a dedicated fault-handling path.

## Project completion

**Final result**
- Implemented a CHIP-8 emulator from scratch in C++17 using SDL2.
- Supports instruction execution, graphics, memory, stack operations, keypad input, timers and sound.
- Includes configurable compatibility presets, command-line ROM loading, runtime controls and CPU fault handling.
- Includes CHIP-8 display-wait behaviour and keyboard-state synchronization after reset.
- Passes the six selected Timendus compatibility tests and runs the tested game collection.
- Includes a custom boot splash screen and a dedicated CPU fault screen.
- Completed M0 through M6.

**Optional future polish**
- Add an audio amplitude ramp to smooth sound transitions.
- Remove duplicate includes and standardise integer type spelling.
- Review small code cleanups and run the full regression suite again before a tagged release.

**Remaining release work**
- Write the GitHub README.
- Add screenshots and a gameplay recording.
- Review the repository and prepare a clean GitHub release.