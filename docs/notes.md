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

## Rules I learned
- `main` must be `int main(int argc, char* argv[])` with SDL on Windows.

## Links
- SDL2 wiki: https://wiki.libsdl.org/SDL2/FrontPage
- SDL2 full guide: https://thenumb.at/cpp-course/sdl2/04/04.html
- Write a CHIP-8 emulator: https://tobiasvl.github.io/blog/write-a-chip-8-emulator/