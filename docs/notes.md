# Notes

## The machine
- Screen: 64x32 monochrome. I store it as `disp[y][x]` (row first).
- Memory: 4096 bytes, 12-bit addresses (0x000 to 0xFFF). Programs load
  at 0x200.
- Timers tick at 60 Hz.
- An opcode is 16 bits but memory is 8 bits wide, so fetching one takes
  two reads.

## ROMs and the fetch
- A ROM is raw bytes in a file (.ch8). No header, no text.
- Open it with `std::ios::binary`. Never read it with `>>`: that parses
  text and skips whitespace.
- A ROM is not only instructions. It can contain sprite data, so its
  length can be odd.
- Opcode = `(memory[pc] << 8) | memory[pc + 1]`. The first byte is the
  high byte.
- Last safe `pc` is 4094, because the fetch also reads `pc + 1`.
- If `pc` goes out of range, halt and print it. Do not wrap or reset:
  that hides the bug.
- `memory[4096] {}` zero-fills the array.

## C++
- Use fixed-width types (`std::uint8_t`, `std::uint16_t`) for memory,
  `pc` and opcodes.
- Hex printing: `std::hex`, `std::uppercase`, `std::setw(4)`,
  `std::setfill('0')`. Needs `<iomanip>`.
- Named constants (`MEMORY_SIZE`, `PROGRAM_START`) instead of 4096 and
  0x200 scattered through the code.
- `ifstream::gcount()` gives how many bytes a `read` actually got.
- `std::hex` and `std::uppercase` stay on for the stream until changed.
  Reset with `std::dec` (and `std::nouppercase`) before printing
  decimal numbers.

## Opcode fields
- family = (op & 0xF000) >> 12, X = (op & 0x0F00) >> 8,
  Y = (op & 0x00F0) >> 4, N = op & 0xF, NN = op & 0xFF, NNN = op & 0xFFF
- In 6A02: 6 is the family, A is the register number (VA), 02 is the value.

## Opcodes so far
- 00E0 clear, 1NNN jump, 6XNN set, 7XNN add (no VF), ANNN set I,
  DXYN draw (XOR, VF = collision)

## DXYN
- Sprite is N bytes tall, 8 wide, top bit is the leftmost pixel.

## Structure
- cpu.* knows bytes only. platform.* knows SDL only. constants.hpp holds
  WIDTH, HEIGHT, SCALE. Window size is WIDTH * SCALE.
  
## SDL functions
- `SDL_CreateWindow`: makes the window, returns null on failure.
- `SDL_CreateRenderer`: draws into a window. Check the vsync flag.
- `SDL_PollEvent`: call in a loop each frame, returns 0 when no
  events are left. Very very imp.
- `SDL_RenderFillRect`: filled rectangle, takes an `SDL_Rect`.
- `SDL_RenderPresent`: shows what was drawn. Once per frame, last.

## Opcodes so far
- 00E0 clear, 00EE return, 1NNN jump, 2NNN call, 3XNN/4XNN skip on
  constant, 5XY0/9XY0 skip on registers, 6XNN set, 7XNN add (no VF),
  8XY0..7/E ALU, ANNN set I, BNNN jump + V0, CXNN random, DXYN draw

## Flags and skips
- Advance pc by 2 right after the fetch. A skip adds another 2.
- VF is the flag register. Compute the flag from the original values,
  store the result, then write VF last, so it still works when X is VF.
- 8XY5 sets VF to 1 when VX >= VY (no borrow). 8XY7 is the reverse.
- 2NNN pushes the advanced pc. 00EE pops it. Check underflow/overflow.

## Unit tests
- A test builds a CPU, writes an instruction at 0x200, runs one
  `executeInstruction`, and checks a register or flag.
- Set `romEnd` or the CPU thinks no program is loaded.
- `static` on a file-level helper means it is private to that file.
- `assert` goes silent in release builds, so prefer a `check` function.
- A struct member without `{}` or `=` holds junk.

## Rules I learned
- Check what `init` returns and stop on failure.
- Window size and draw scale come from the same constants.

## Links
- SDL2 wiki: https://wiki.libsdl.org/SDL2/FrontPage
- SDL2 full guide: https://thenumb.at/cpp-course/sdl2/04/04.html
- Write a CHIP-8 emulator: https://tobiasvl.github.io/blog/write-a-chip-8-emulator/