# CHIP-8 Notes

## The machine

- Screen: 64×32 monochrome pixels. I store it as `disp[y][x]` (row first).
- Memory: 4096 bytes, with addresses from `0x000` to `0xFFF`.
- Programs normally load at `0x200`.
- 16 general-purpose 8-bit registers: `V0` to `VF`. `VF` is also used as a flag register.
- Index register `I` is 16-bit in my implementation.
- Stack stores return addresses for subroutine calls.
- Timers: delay timer and sound timer, both tick at 60 Hz.
- Keypad: 16 hexadecimal keys (0-F).
- An opcode is 16 bits, but memory is 8 bits wide, so fetching one takes two reads.

## ROMs and the fetch

- A ROM is raw bytes in a file (`.ch8`). It has no header or text format.
- Open it with `std::ios::binary`. Never read it with `>>`: that parses text and skips whitespace.
- A ROM is not only instructions. It can contain sprite data, so its length can be odd.
- Opcode = `(memory[pc] << 8) | memory[pc + 1]`. The first byte is the high byte.
- The last safe memory address for the first byte of an opcode is `4094`, because the fetch also reads `pc + 1`.
- Check that both bytes of an opcode are within memory before fetching.
- If `pc` goes out of range, halt and report it. Do not wrap or reset: that hides the bug.
- `memory[4096] {}` creates a zero-initialised array.
- ROM loading starts at `PROGRAM_START` (`0x200`).
- `romEnd` tracks the end of the bytes actually loaded.
- An odd ROM length is valid. Do not assume every byte belongs to a complete instruction.
- `romEnd` helps detect execution beyond the loaded program, but memory bounds and ROM bounds are different checks.

## C++

- Use fixed-width types (`std::uint8_t`, `std::uint16_t`) for memory, `pc` and opcodes.
- Hex printing: `std::hex`, `std::uppercase`, `std::setw(4)`, `std::setfill('0')`. Needs `<iomanip>`.
- Named constants (`MEMORY_SIZE`, `PROGRAM_START`) instead of scattering `4096` and `0x200` through the code.
- `ifstream::gcount()` gives how many bytes a `read` actually got.
- `std::hex` and `std::uppercase` stay on for the stream until changed. Reset with `std::dec` and `std::nouppercase` before printing decimal numbers.
- A constructor runs automatically when an object is created.
- `std::array` provides a fixed-size array and can be zero-initialised with `{}`.
- `std::mt19937` is a random number generator; a distribution determines the range of generated values.
- `std::uint8_t` arithmetic can overflow. Use a wider type when calculating carry or other intermediate results.
- Include the header that declares the standard-library feature you use.

## Opcode fields

- Family = `(op & 0xF000) >> 12`
- X = `(op & 0x0F00) >> 8`
- Y = `(op & 0x00F0) >> 4`
- N = `op & 0x000F`
- NN = `op & 0x00FF`
- NNN = `op & 0x0FFF`
- In `6A02`: `6` is the family, `A` is the register number (`VA`), and `02` is the value.
- Hexadecimal register numbers range from 0 to F.

## Implemented opcodes

| Opcode | Meaning |
|---|---|
| `00E0` | Clear display |
| `00EE` | Return from subroutine |
| `1NNN` | Jump to address NNN |
| `2NNN` | Call subroutine at NNN |
| `3XNN` | Skip if VX == NN |
| `4XNN` | Skip if VX != NN |
| `5XY0` | Skip if VX == VY |
| `6XNN` | Set VX = NN |
| `7XNN` | Add NN to VX (no VF change) |
| `8XY0` | Set VX = VY |
| `8XY1` | VX = VX OR VY |
| `8XY2` | VX = VX AND VY |
| `8XY3` | VX = VX XOR VY |
| `8XY4` | Add VY to VX, VF = carry |
| `8XY5` | Subtract VY from VX, VF = no borrow |
| `8XY6` | Shift VX right, VF = shifted-out bit |
| `8XY7` | VX = VY - VX, VF = no borrow |
| `8XYE` | Shift VX left, VF = shifted-out bit |
| `9XY0` | Skip if VX != VY |
| `ANNN` | Set I = NNN |
| `BNNN` | CHIP-8: jump to NNN + V0; CHIP-48: jump to NN + VX |
| `CXNN` | VX = random byte AND NN |
| `DXYN` | Draw N-byte sprite at VX, VY |
| `EX9E` | Skip if key in VX is pressed |
| `EXA1` | Skip if key in VX is not pressed |
| `FX07` | VX = delay timer |
| `FX0A` | Wait for a keypress and store it in VX |
| `FX15` | Delay timer = VX |
| `FX18` | Sound timer = VX |
| `FX1E` | I = I + VX |
| `FX29` | Set I to the font address for VX |
| `FX33` | Store VX as three BCD digits in memory |
| `FX55` | Store V0 through VX in memory |
| `FX65` | Load V0 through VX from memory |

- Legacy `0NNN` SYS instructions are not implemented.
- Unknown or unsupported opcodes return failure and stop execution.
- Invalid register values, memory accesses and stack operations are checked rather than silently accepted.

## DXYN

- Sprite is N bytes tall and 8 pixels wide.
- Each byte represents one row.
- Top bit is the leftmost pixel.
- Drawing uses XOR: drawing a lit pixel over another lit pixel turns it off.
- VF is set to 1 if any lit pixel is turned off; otherwise 0.
- Sprite clipping or wrapping is controlled through the compatibility settings.
- N = 0 draws zero rows in the current implementation.
- The sprite bytes are read from memory starting at address `I`.
- Check sprite memory bounds before reading.
- The display is CPU state. The CPU changes pixels; the platform only renders them.
- With the `displayWait` quirk enabled, drawing waits for the next display update before executing.

## Flags and skips

- Advance `pc` by 2 after fetching an instruction. A skip adds another 2.
- VF is the flag register. Compute the flag from the original values, store the result, then write VF last. This matters when X is F.
- `8XY4` sets VF to 1 on carry.
- `8XY5` sets VF to 1 when VX >= VY (no borrow).
- `8XY7` sets VF to 1 when VY >= VX (no borrow).
- `8XY6` and `8XYE` shift VX in place in the current implementation.
- `8XY1`, `8XY2` and `8XY3` leave VF unchanged under the default `chip48` preset.
- `2NNN` pushes the already-advanced `pc`. `00EE` pops it.
- Check stack underflow and overflow.
- `7XNN` does not change VF.
- A skip instruction must skip exactly one two-byte instruction.

## Timers

- CHIP-8 has two timers: delay and sound.
- Both count down at 60 Hz.
- `FX07` reads the delay timer into VX.
- `FX15` sets the delay timer from VX.
- `FX18` sets the sound timer from VX.
- `tickTimers()` decrements each timer if it is greater than zero.
- The main loop uses a timer accumulator to update the timers at approximately 60 Hz.
- The timers continue updating while `FX0A` is waiting for a keypress.
- Pausing the emulator stops instruction execution and timer updates.
- Instruction execution speed and timer frequency are separate.
- A more precise future timing implementation could use elapsed time or SDL performance counters instead of relying only on frame delays.

## Keypad

- CHIP-8 has 16 keys, numbered 0 through F.
- Physical keyboard mapping:

| Physical key | CHIP-8 key |
|---|---|
| `1 2 3 4` | `1 2 3 C` |
| `Q W E R` | `4 5 6 D` |
| `A S D F` | `7 8 9 E` |
| `Z X C V` | `A 0 B F` |

- `keys` stores whether each key is currently held.
- `keyPressed` stores new keydown events.
- `EX9E` and `EXA1` use held-key state.
- `FX0A` waits for a new keypress, then stores the key number in VX.
- While waiting for `FX0A`, instruction execution pauses, but event handling, rendering and timer updates continue.
- A keydown event and a held key are different things: a key can remain held after its initial keydown event.
- Ignore repeated SDL keydown events when processing a new keypress if they are generated by keyboard repeat.
- After resetting the emulator, synchronise the held-key state with the physical keyboard so keys already held are not incorrectly treated as new presses.

## Font

- CHIP-8 has 16 built-in hexadecimal characters (0-F).
- Each character is 4 pixels wide and 5 pixels tall.
- Each character occupies 5 bytes.
- Font data starts at `FONT_START` (`0x050`).
- The CPU constructor copies the font bytes into memory.
- `FX29` sets I to the address of the character represented by VX:
  `I = FONT_START + (VX * 5)`.
- Validate that VX is between 0 and F before using it as a font character.

## BCD and memory operations

- `FX33`: converts VX into hundreds, tens and ones.
  - `memory[I]` = hundreds
  - `memory[I+1]` = tens
  - `memory[I+2]` = ones
- `FX55`: stores V0 through VX starting at memory[I].
- `FX65`: loads V0 through VX from memory[I].
- The current implementation leaves I unchanged after `FX55` and `FX65` under the default `chip48` preset.
- Check memory bounds before reading or writing.
- The number of bytes transferred by `FX55` and `FX65` is X + 1.
- These instructions include both V0 and VX.

## Compatibility quirks and presets

Different CHIP-8 interpreters historically behaved differently. Quirks allow the emulator to reproduce some of those differences.

Current quirk settings:

- `shiftUsesVY`: use VY as the source for `8XY6` and `8XYE`, then store the shifted result in VX.
- `loadStoreIncrementsI`: increment I after `FX55` and `FX65`.
- `clipSprites`: clip sprites at screen edges instead of wrapping them.
- `jumpUsesVX`: use the CHIP-48-style `BXNN` jump, where the target is VX + NN.
- `logicResetsVF`: set VF to zero after `8XY1`, `8XY2` and `8XY3`.
- `displayWait`: wait for the next display update before executing a drawing instruction.

Available presets:

| Preset | Behaviour |
|---|---|
| `chip8` | Older CHIP-8-style shifts, memory-transfer and jump behaviours; clipping and display-wait enabled |
| `chip48` | VX-based shifts, unchanged I, clipped sprites and CHIP-48-style jump; display-wait disabled |
| `schip` | Currently an alias for the `chip48` preset; this does not mean full Super-CHIP support |
| `custom` | Uses the individually configured custom quirk values |

Current default preset: `chip48`.

The default `chip48` behaviour is:

- Shifts use VX.
- `FX55` and `FX65` leave I unchanged.
- Sprites are clipped at screen edges.
- `BNNN` uses the CHIP-48-style jump target: VX + NNN.
- Logic operations leave VF unchanged.
- Display-wait behaviour is disabled.

The `chip8` preset enables the older behaviours:

- Shifts use VY as the source.
- `FX55` and `FX65` increment I.
- `BNNN` uses NNN + V0.
- Logic operations reset VF to zero.
- Display-wait behaviour is enabled.
- Sprites are clipped at screen edges in the current implementation.

- Quirks are compatibility choices, not additional opcodes.
- The same ROM can behave differently under different compatibility settings.
- Test each quirk independently so one setting does not accidentally affect another.
- The `schip` preset is only an alias at this stage. Super-CHIP-specific instructions and display modes are not implemented.

## Sound output

- The sound timer is part of the CPU state.
- When the sound timer is greater than zero, the emulator produces a simple buzzer sound.
- When it reaches zero, the sound stops.
- Actual audio output uses SDL2's audio API. SDL2_mixer is not required for a simple square-wave buzzer.
- The current implementation generates a 440 Hz square wave.
- Audio uses a 44100 Hz sample rate and signed 16-bit mono samples.
- The audio callback generates samples for SDL.
- `setSound()` controls whether the sound is playing.
- The main loop connects the sound timer to audio playback.
- Audio playback has been implemented and tested successfully with the Timendus sound test.

## Reset and runtime controls

- Reset clears the CPU/game state and reloads the ROM.
- Reset restores registers, memory, display, stack, timers and keypad state.
- The built-in font must be copied into memory again after clearing memory.
- Reset preserves the emulator's compatibility configuration and random generator state.
- The current runtime controls are:

| Key | Action |
|---|---|
| `P` | Pause / resume |
| `-` | Decrease emulation speed |
| `=` | Increase emulation speed |
| `Backspace` | Reset and reload the current ROM |

- The speed control changes the instruction execution rate.
- The current speed range is 60–6000 instructions per second.
- The speed setting is separate from CPU state.
- Event handling and rendering continue while paused.

## Structure

- `cpu.*` knows bytes only. No SDL headers or SDL calls.
- `platform.*` knows SDL only: window, events, keyboard, rendering and audio.
- `constants.hpp` holds WIDTH, HEIGHT, SCALE, MEMORY_SIZE, PROGRAM_START and other shared constants.
- `main.cpp` connects CPU and platform.
- CPU owns the display array. Platform receives it and renders it.
- CPU logic remains testable without opening an SDL window.
- The CPU and platform do not include each other's headers.
- `main.cpp` is the part that connects them.
- Emulator state is kept inside the CPU object instead of using globals.

## Main loop

The main loop coordinates the CPU and platform.

A typical frame:

1. Poll and process SDL events.
2. Update CHIP-8 key states.
3. Handle reset requests.
4. If not paused or waiting for a key, execute instructions at the configured speed.
5. Update the delay and sound timers at approximately 60 Hz using the timer accumulator, unless paused.
6. Update sound output based on the sound timer.
7. Render the display.
8. Wait until the next frame.

- `SDL_PollEvent` must be called repeatedly until the event queue is empty.
- Do not block the main loop while waiting for `FX0A`.
- Do not let a waiting `FX0A` stop event handling or timer updates.
- Instructions per second is a speed control, not a replacement for proper timer timing.
- Rendering and event processing continue while paused.
- When `displayWait` is enabled, a drawing instruction waits for the next display update rather than repeatedly drawing in the same frame.

## SDL functions

- `SDL_CreateWindow`: makes the window and returns null on failure.
- `SDL_CreateRenderer`: creates a renderer for a window. Check the renderer flags, including vsync if used.
- `SDL_PollEvent`: call in a loop each frame; returns 0 when no events are left. Very important.
- `SDL_RenderFillRect`: draws a filled rectangle and takes an `SDL_Rect`.
- `SDL_RenderPresent`: shows what was drawn. Once per frame, last.
- `SDL_Delay`: pauses execution for a specified number of milliseconds.
- `SDL_Init`: initializes SDL subsystems. Check its return value.
- `SDL_Quit`: shuts down SDL.
- `SDL_OpenAudioDevice`: opens an audio device.
- `SDL_PauseAudioDevice`: starts or pauses audio playback.
- `SDL_LockAudioDevice` and `SDL_UnlockAudioDevice`: protect shared audio state when it is accessed from both the main thread and audio callback.
- `SDL_CloseAudioDevice`: closes the audio device.
- Shut down audio before quitting SDL.

## Unit tests

- A test builds a CPU, writes an instruction at `0x200`, runs one `executeInstruction`, and checks a register, memory location or flag.
- Set `romEnd` or the CPU thinks no program is loaded.
- `static` on a file-level helper means it is private to that file.
- `assert` goes silent in release builds, so prefer a `check` function.
- A struct member without `{}` or `=` holds junk if it is a built-in type.
- Test normal cases, boundary cases and interactions between registers.
- Test flag behaviour when X or Y is F.
- Test stack underflow and overflow.
- Test invalid memory access and invalid key values.
- Test both held-key state and new keypress events.
- External ROM tests are useful because they test multiple instructions and systems working together.
- A passing unit test checks the cases you wrote; it does not prove every possible case is correct.

## Testing

My own unit tests cover individual instruction behaviour, including arithmetic, flags, skips, stack operations, key handling and other core behaviour.

The following Timendus tests passed:

- IBM Logo
- Corax+ Opcode
- Flags
- Quirks
- Keypad
- Sound

Real games tested successfully:

- Pong
- Space Invaders
- Tetris
- Breakout

- Passing the Timendus tests gives confidence in opcode behaviour, flags, selected quirks, keypad handling and sound output.
- Real games test multiple parts of the emulator working together, including input, graphics, timing and compatibility.
- Passing tests does not guarantee every commercial or homebrew ROM will work perfectly.

## Game ROM sources

The ROM files are stored separately from the emulator project.

| Game | ROM file | Source |
|---|---|---|
| Pong | `pong.ch8` | Exact download URL to be added |
| Space Invaders | `space_invaders.ch8` | Exact download URL to be added |
| Tetris | `tetris.ch8` | Exact download URL to be added |
| Breakout | `breakout.ch8` | Exact download URL to be added |

**Note:** The exact download websites were not recorded in the notes or earlier conversation history I could retrieve. Add the original source URLs here rather than guessing. Check the ROMs' redistribution terms before including any of them in the public GitHub repository.

## M5: Core emulator completion

M5 is complete.

Implemented:

- Core CHIP-8 opcode set, excluding legacy `0NNN`.
- CPU state, memory, stack and display.
- ROM loading.
- Timers and keypad input.
- `FX0A` key waiting.
- Font, BCD and memory instructions.
- Compatibility quirks, including display-wait behaviour.
- Pause and resume.
- Speed controls.
- Reset and ROM reload.
- SDL2 square-wave audio connected to the sound timer.
- Own unit tests and Timendus tests.

## M6: Usability, games and release

M6 is complete.

Implemented:

- Command-line ROM loading instead of a hardcoded ROM path.
- Selectable compatibility presets.
- Real-game testing with Pong, Space Invaders, Tetris and Breakout.
- Compatibility and gameplay fixes discovered during testing.
- Custom boot splash screen displaying `PELIT` and `RITHUL'S CHIP 8`.
- Fault handling for invalid opcodes, stack errors, memory access and program-counter errors.
- Fault display that keeps the SDL window open and allows reset.
- Pause, speed controls and ROM reset.

The emulator implementation and real-game testing are complete. The remaining work is release documentation and presentation.

## Remaining release work

- Finish the README with build instructions, controls, features and screenshots.
- Include the technical/architecture notes.
- Add screenshots or a short gameplay recording.
- Add the exact game ROM source links to this document.
- Review the repository structure and remove unnecessary build files or temporary files.
- Check that a fresh clone can be built using the documented instructions.
- Prepare the GitHub repository for public viewing.

**Release goal:** A polished CHIP-8 emulator that can load and play real games, with documented controls, build instructions, architecture and a presentable GitHub repository.

## Rules I learned

- Check what `init` returns and stop on failure.
- Window size and draw scale should come from the same constants.
- Keep CPU logic independent from SDL.
- Test each instruction and also test the emulator as a complete system.
- Don't silently hide invalid memory access or program-counter errors.
- Understand the code instead of blindly copying it.
- Keep the implementation simple enough that I can explain every part.
- Passing tests is important, but actually playing games is the real test of the emulator.

## Links and references

### CHIP-8 documentation and testing

- SDL2 wiki: https://wiki.libsdl.org/SDL2/FrontPage
- SDL2 full guide: https://thenumb.at/cpp-course/sdl2/04/04.html
- Write a CHIP-8 emulator: https://tobiasvl.github.io/blog/write-a-chip-8-emulator/
- Timendus CHIP-8 test suite: https://github.com/Timendus/chip8-test-suite
- Game ROM source collection: https://github.com/kripod/chip8-roms/blob/master/games/
