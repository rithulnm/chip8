# PELIT — CHIP-8 Debugger & Emulator

PELIT is a CHIP-8 debugger with reverse execution and deterministic replay, built on top of a CHIP-8 emulator. It is written in **C++17**, using **SDL2** and **Dear ImGui**.

Run a ROM, pause it, step backward through recorded execution, and replay it forward to the exact same machine state. Breakpoints can be unconditional, conditional on a register, or triggered by a memory write.

The CPU and debugger backend are kept independent of the platform and the UI.

<p align="center">
  <img src="docs/images/debugger-demo.gif" width="800" alt="PELIT debugger demo: run, pause, step back and forward, set a breakpoint, continue">
</p>

## Debugger

<p align="center">
  <img src="docs/images/disassembly-breakpoint.png" width="800" alt="PELIT debugger paused at a breakpoint in the Disassembly tab">
  <br><em>Paused at an instruction breakpoint. The Disassembly tab shows the current PC, control-flow targets, and the breakpoint gutter.</em>
</p>

<table align="center">
  <tr>
    <td align="center" width="50%">
      <img src="docs/images/conditional-breakpoint.png" width="380" alt="Conditional breakpoint configuration popup">
      <br><sub><strong>Conditional breakpoint:</strong> pause at an address only when a register comparison holds.</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/images/memory-write-breakpoint.png" width="380" alt="Memory tab with an active memory-write breakpoint">
      <br><sub><strong>Memory-write breakpoint:</strong> pause when a chosen address is written.</sub>
    </td>
  </tr>
</table>

<p align="center">
  <img src="docs/images/watch-tab.png" width="600" alt="Watch tab showing current and previous values">
  <br><em>Watch expressions with current and previous values. The history counter shows a replayable future after stepping back.</em>
</p>

## Features

### Debugger

- **Instruction disassembly:** View decoded instructions, addresses, opcodes, and control-flow information.
- **Breakpoints:** Set and remove instruction breakpoints directly from the disassembly view.
- **Conditional breakpoints:** Pause execution when a selected register satisfies a comparison against a specified value.
- **Memory-write breakpoints:** Pause when a selected memory address is written to.
- **Reverse execution:** Step backward and forward through recorded execution history.
- **Deterministic history:** Restore previous machine states and replay recorded execution.
- **Register inspection:** Monitor general-purpose registers, special registers, timers, and the stack.
- **Memory inspection:** Browse all memory, ROM memory, and interpreter memory. Inspect individual bytes and manage memory-write breakpoints.
- **Watch expressions:** Monitor registers and memory addresses, including changes in their values.
- **Execution controls:** Pause, resume, reset, adjust execution speed, and navigate execution history.

### CHIP-8 Emulator

- 64 × 32 monochrome display.
- CHIP-8 CPU and instruction emulation.
- 16-key CHIP-8 keypad input.
- Delay and sound timers running at 60 Hz.
- 440 Hz square-wave buzzer audio.
- Compatibility presets: `chip8`, `chip48`, `schip`, and `custom`.
- Pause, resume, speed adjustment, and ROM reset.
- CPU fault handling for invalid instructions, memory access, and stack errors.
- Deterministic random-number generation with configurable seeds.

### Architecture

- CPU and debugger backend separated from SDL2 and ImGui.
- Machine-state serialization and restoration.
- State hashing for validating deterministic execution.
- Diff-based execution history: only changed bytes are stored per step.
- Modular UI panels and debugger workspace tabs.

## Requirements

The build instructions below use **Windows with MSYS2 MinGW64**.

You will need:

- A C++17-compatible compiler.
- CMake 3.20 or newer.
- Ninja.
- SDL2.
- Dear ImGui source files in `external/imgui`.
- MSYS2 MinGW64 environment.

## Build

### 1. Install dependencies

Open the **MSYS2 MinGW64** terminal and install the required packages:

```bash
pacman -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja mingw-w64-x86_64-SDL2
```

### 2. Clone the repository

```bash
git clone --recurse-submodules https://github.com/rithulnm/chip8.git
cd chip8
```

### 3. Configure and build

Run these commands from the project root:

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

This builds the PELIT application and the test executables.

## Running PELIT

PELIT loads CHIP-8 ROM files (`.ch8`). The repository includes a small ROM used for testing debugger execution history. Other CHIP-8 programs must be obtained separately.

### 1. Get a CHIP-8 ROM

Here are two sources for finding CHIP-8 programs:

- [**CHIP-8 Community Archive**](https://github.com/JohnEarnest/chip8Archive) — a community archive of CHIP-8 programs. You can browse its [compiled ROM files](https://github.com/JohnEarnest/chip8Archive/tree/master/roms).
- [**Zophar's Domain — CHIP-8 Games Pack**](https://www.zophar.net/pdroms/chip8/chip-8-games-pack.html) — a collection listed by its distributor as public domain.

For the Community Archive:

1. Open the GitHub repository.
2. Select **Code → Download ZIP** and extract the downloaded archive.
3. Open the archive's `roms` directory.
4. Check `programs.json` to identify programs marked with `"platform": "chip8"`.
5. Choose a compiled `.ch8` file.

Prefer standard CHIP-8 programs. PELIT does not implement the full Super-CHIP or XO-CHIP instruction sets.

### 2. Place the ROM

Create a `roms` directory if it does not already exist:

```bash
mkdir -p roms
```

Copy the downloaded `.ch8` file into this directory.

### 3. Launch PELIT

```bash
./build/chip8.exe roms/your-game.ch8
```

### Command-line options

**Select a compatibility preset:**

```bash
./build/chip8.exe roms/your-game.ch8 --preset chip8
```

Available presets:

| Preset | Description |
|---|---|
| `chip8` | Original CHIP-8 interpreter behaviour |
| `chip48` | CHIP-48-style interpreter behaviour; default |
| `schip` | Alias for `chip48`; does not add full Super-CHIP support |
| `custom` | Custom preset |

**Set a deterministic random seed:**

```bash
./build/chip8.exe roms/your-game.ch8 --seed 12345
```

The seed controls the emulator's xorshift32 random-number generator. Providing the same initial seed and inputs allows execution to be reproduced.

Both options can be combined:

```bash
./build/chip8.exe roms/your-game.ch8 --preset chip48 --seed 12345
```

## Controls

### Emulator and debugger controls

| Key | Action |
|---|---|
| `P` | Pause / resume |
| `[` | Step backward |
| `]` | Step forward |
| `Backspace` | Reset the current ROM |
| `-` | Decrease execution speed |
| `=` | Increase execution speed |
| `Window close` | Exit PELIT |

The execution speed can also be adjusted using the controls in the debugger interface.

### CHIP-8 keypad

The PC keyboard is mapped to the 16-key CHIP-8 keypad:

| CHIP-8 keypad | PC keyboard |
|---|---|
| `1 2 3 C` | `1 2 3 4` |
| `4 5 6 D` | `Q W E R` |
| `7 8 9 E` | `A S D F` |
| `A 0 B F` | `Z X C V` |

## Debugger Overview

The debugger workspace contains four tabs:

- **Watch:** Add register or memory expressions to monitor their current and previous values.
- **Disassembly:** Inspect decoded instructions and control flow, navigate addresses, and manage instruction breakpoints.
- **Registers:** Inspect general-purpose registers, special registers, timers, and stack contents.
- **Memory:** Browse memory regions, inspect selected bytes, and manage memory-write breakpoints.

### Breakpoints

Instruction breakpoints can be toggled directly in the disassembly view.

Conditional breakpoints support the following comparison operators:

- `==` Equal
- `!=` Not equal
- `<` Less than
- `>` Greater than
- `<=` Less than or equal
- `>=` Greater than or equal

Conditions can be configured against general-purpose and special registers.

Memory-write breakpoints can be added to individual addresses from the Memory tab. Execution pauses when the selected address is written.

### Execution History

PELIT records machine-state changes and input state during execution.

The debugger supports:

- Stepping backward through recorded execution.
- Stepping forward through recorded execution.
- Restoring previous machine states.
- Replaying recorded execution deterministically.
- Continuing execution from an earlier point, creating a new history branch.

The execution history has a maximum capacity of **10,000 records**.

## Running the Tests

Build the project first:

```bash
cmake --build build
```

Run the test executables individually:

```bash
./build/chip8_tests.exe
./build/xorshift_tests.exe
./build/hash_tests.exe
./build/disassembler_tests.exe
./build/breakpoint_tests.exe
```

Alternatively, run the registered tests through CTest:

```bash
ctest --test-dir build --output-on-failure
```

<p align="center">
  <img src="docs/images/tests.png" width="700" alt="CTest output showing all test suites passing">
</p>

The test suites cover:

- CHIP-8 instruction execution and CPU behaviour.
- Xorshift32 random-number generation.
- Machine-state hashing and restoration.
- Instruction disassembly and control-flow analysis.
- Breakpoint behaviour.

### CHIP-8 Compatibility Testing

To test compatibility with established CHIP-8 behaviour, PELIT has been tested with the [Timendus CHIP-8 test suite](https://github.com/Timendus/chip8-test-suite).

Verified tests include:

- IBM Logo
- Corax+ Opcode Test
- Flags Test
- Quirks Test
- Keypad Test
- Sound Test

Real-game testing has included Pong, Space Invaders, Tetris, and Breakout.

## Project Structure

```text
chip8/
├── src/
│   ├── ui/
│   │   ├── disassembly_tab.cpp
│   │   ├── disassembly_tab.hpp
│   │   ├── memory_tab.cpp
│   │   ├── memory_tab.hpp
│   │   ├── panels.cpp
│   │   ├── panels.hpp
│   │   ├── registers_tab.cpp
│   │   ├── registers_tab.hpp
│   │   ├── ui_common.hpp
│   │   ├── watch_tab.cpp
│   │   └── watch_tab.hpp
│   ├── audio.cpp
│   ├── audio.hpp
│   ├── constants.hpp
│   ├── cpu.cpp
│   ├── cpu.hpp
│   ├── disassembler.cpp
│   ├── disassembler.hpp
│   ├── events.cpp
│   ├── events.hpp
│   ├── fonts.hpp
│   ├── input.hpp
│   ├── machine.cpp
│   ├── machine.hpp
│   ├── main.cpp
│   ├── platform.cpp
│   ├── platform.hpp
│   ├── splash.cpp
│   ├── splash.hpp
│   ├── ui.cpp
│   ├── ui.hpp
│   └── xorshift.hpp
├── tests/
│   ├── test_cpu.cpp
│   ├── test_breakpoint.cpp
│   ├── test_disassembler.cpp
│   ├── test_hash.cpp
│   └── tests_xorshift.cpp
├── docs/
│   ├── images/
│   │   ├── conditional-breakpoint.png
│   │   ├── debugger-demo.gif
│   │   ├── disassembly-breakpoint.png
│   │   ├── memory-write-breakpoint.png
│   │   ├── tests.png
│   │   └── watch-tab.png
│   ├── debuggerDevlog.md
│   ├── debuggerNotes.md
│   ├── emulatorDevlog.md
│   └── emulatorNotes.md
├── roms/
├── CMakeLists.txt
├── LICENSE
└── README.md
```

### Main Components

| Component | Responsibility |
|---|---|
| `cpu` | CHIP-8 CPU, instruction execution, registers, memory, timers, and display state |
| `machine` | Deterministic execution, state serialization, hashing, history, and breakpoints |
| `disassembler` | Opcode decoding and control-flow information |
| `platform` | SDL2 window, renderer, and platform initialization |
| `audio` | SDL2 audio initialization and sound generation |
| `events` | SDL event handling, keyboard input, and execution controls |
| `splash` | Startup splash screen and CPU fault screen |
| `ui` | ImGui initialization, frame coordination, and rendering |
| `ui/` | Debugger panels and workspace tabs |

## Limitations

- The `0NNN` SYS instruction is not implemented.
- Full Super-CHIP and XO-CHIP support is not implemented.
- The `schip` preset is only an alias for `chip48`; it does not enable Super-CHIP instructions or display modes.
- Full execution-session replay and replay-file saving/loading are not implemented. Replay works over the recorded history window.
- Third-party game ROMs must be obtained separately.

## License

PELIT is licensed under the [MIT License](LICENSE).
