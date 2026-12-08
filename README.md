# PELIT — CHIP-8 Emulator

A CHIP-8 emulator written in **C++17** using **SDL2**.

PELIT implements the core CHIP-8 instruction set, graphics, keypad input, timers, and sound. It also includes compatibility presets for different CHIP-8 interpreter behaviours.

## Screenshots

<p align="center">
  <img src="docs/images/boot.png" width="500" alt="PELIT boot screen">
</p>

<table>
  <tr>
    <td align="center">
      <img src="docs/images/tetris.png" width="400" alt="Tetris">
      <br>Tetris
    </td>
    <td align="center">
      <img src="docs/images/spaceInvaders.png" width="400" alt="Space Invaders">
      <br>Space Invaders
    </td>
  </tr>
  <tr>
    <td colspan="2" align="center">
      <img src="docs/images/dinorun.png" width="400" alt="Dino Run">
      <br>Dino Run
    </td>
  </tr>
</table>

## Gameplay Demo

<p align="center">
  <img src="docs/images/demo.gif" width="600" alt="Brix gameplay demo">
</p>


## Features

- **64 × 32 monochrome display**
- CHIP-8 CPU and instruction emulation
- 16-key CHIP-8 keypad input
- Delay and sound timers running at 60 Hz
- 440 Hz square-wave buzzer audio
- Compatibility presets: `chip8`, `chip48`, `schip`, and `custom`
- Pause, resume, speed adjustment, and ROM reset
- CPU fault handling for invalid instructions, memory access, and stack errors
- Command-line ROM loading
- SDL2-based graphics, keyboard input, and audio
- CPU implementation separated from the SDL2 platform layer

## Requirements

The build instructions below use **Windows with MSYS2 MinGW64**.

You will need:

- A C++17-compatible compiler
- CMake 3.20 or newer
- Ninja
- SDL2
- MSYS2 MinGW64 environment

## Build

### 1. Install dependencies

Open the **MSYS2 MinGW64** terminal and install the required packages:

```bash
pacman -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja mingw-w64-x86_64-SDL2
```

### 2. Clone the repository

```bash
git clone https://github.com/rithulnm/chip8.git
cd chip8
```

### 3. Configure and build

Run these commands from the project root:

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

This configures the project with CMake and builds the emulator and CPU test executable.

## Run PELIT

PELIT loads CHIP-8 ROM files (.ch8). The repository includes a few original ROMs used for development and demonstration. Third-party game ROMs are not bundled and must be obtained separately.

### 1. Get a CHIP-8 ROM

Here are two sources for finding CHIP-8 programs:

- [**CHIP-8 Community Archive**](https://github.com/JohnEarnest/chip8Archive) — a community archive of CHIP-8 programs. The repository places its contents under the CC0 licence. You can browse its [compiled ROM files](https://github.com/JohnEarnest/chip8Archive/tree/master/roms).
- [**Zophar's Domain — CHIP-8 Games Pack**](https://www.zophar.net/pdroms/chip8/chip-8-games-pack.html) — a collection listed by its distributor as public domain. It includes classic games such as Pong, Tetris, and Invaders.

For the Community Archive:

1. Open the GitHub repository.
2. Select **Code → Download ZIP** and extract the downloaded archive.
3. Open the archive's `roms` directory.
4. Check `programs.json` in the archive to identify programs marked with `"platform": "chip8"`.
5. Choose a compiled `.ch8` file from the `roms` directory.

Prefer standard `chip8` programs. PELIT does not implement the full Super-CHIP or XO-CHIP instruction sets.

### 2. Place the ROM

If the roms directory does not already exist, create it:

```bash
mkdir -p roms
```

Copy the downloaded `.ch8` file into this directory.

Your project should now look something like this:

```text
chip8/
├── build/
├── roms/
│   └── your-game.ch8
├── src/
├── tests/
├── CMakeLists.txt
└── README.md
```

`your-game.ch8` is an example filename. Use the actual filename of the ROM you downloaded.

### 3. Launch the game

From the PELIT project directory:

```bash
./build/chip8.exe roms/your-game.ch8
```

To select a compatibility preset:

```bash
./build/chip8.exe roms/your-game.ch8 --preset chip8
```

Available presets:

| Preset   | Description                                              |
| -------- | -------------------------------------------------------- |
| `chip8`  | Original CHIP-8 interpreter behaviour                    |
| `chip48` | CHIP-48-style interpreter behaviour; default             |
| `schip`  | Alias for `chip48`; does not add full Super-CHIP support |
| `custom` | Custom preset                                            |

The default preset is `chip48`.

Some ROMs rely on specific interpreter quirks. When a game behaves incorrectly, try another compatibility preset.

**ROM licensing:** ROMs are separate from PELIT. Check the licence and attribution requirements of individual programs before redistributing them. PELIT does not claim ownership of third-party games.

## Controls

| Key            | Action                   |
| -------------- | ------------------------ |
| `P`            | Pause / resume           |
| `=`            | Increase emulation speed |
| `-`            | Decrease emulation speed |
| `Backspace`    | Reset the current ROM    |
| `Window close` | Exit PELIT               |

The PC keyboard is also mapped to the 16-key CHIP-8 keypad.

| CHIP-8 keypad | PC keyboard |
| ------------- | ----------- |
| `1 2 3 C`     | `1 2 3 4`   |
| `4 5 6 D`     | `Q W E R`   |
| `7 8 9 E`     | `A S D F`   |
| `A 0 B F`     | `Z X C V`   |

## Running the tests

Build the project, then run the CPU test executable:

```bash
./build/chip8_tests.exe
```

The CPU tests cover instruction execution, arithmetic, flags, stack operations, keypad input, memory operations, and other core functionality.

To run the Timendus tests, download the ROMs separately from the [official Timendus CHIP-8 test suite](https://github.com/Timendus/chip8-test-suite).

The following tests have been verified:

- IBM Logo
- Corax+ Opcode Test
- Flags Test
- Quirks Test
- Keypad Test
- Sound Test

Real-game testing has included Pong, Space Invaders, Tetris, and Breakout.

## Project structure

```text
chip8/
├── src/
│   ├── constants.hpp
│   ├── cpu.cpp
│   ├── cpu.hpp
│   ├── fonts.hpp
│   ├── main.cpp
│   ├── platform.cpp
│   └── platform.hpp
├── tests/
│   └── test_cpu.cpp
├── docs/
│   ├── devlog.md
│   └── notes.md
├── roms/
│   ├── d011.ch8
│   ├── faultTest.ch8
│   ├── pelit_splash.ch8
│   ├── rom1.ch8
│   ├── rom2.ch8
│   ├── rom3.ch8
│   └── smiley_rom.ch8
├── CMakeLists.txt
├── .gitignore
└── README.md
```

- **CPU:** Instruction decoding and CHIP-8 emulation, independent of SDL2.
- **Platform:** SDL2 window, rendering, keyboard input, and audio.
- **Main:** Application setup, ROM execution loop, and command-line handling.
- **Tests:** Standalone CPU tests.

## Limitations

- The `0NNN` SYS instruction is not implemented.
- Full Super-CHIP and XO-CHIP support is not implemented.
- The `schip` preset is only an alias for `chip48`; it does not enable Super-CHIP instructions or display modes.
- Third-party game ROMs must be obtained separately.


## License

PELIT is licensed under the [MIT License](LICENSE).