# PELIT Debugger — Technical Notes

## 1. Purpose

The PELIT debugger extends the CHIP-8 emulator with tools to inspect, control, and navigate machine execution.

Its main capabilities are:

- Instruction-by-instruction execution.
- Pause and resume controls.
- Machine-state inspection.
- Instruction and conditional breakpoints.
- Memory-write breakpoints.
- Reverse and forward execution.
- Deterministic restoration of previously recorded states.
- Disassembly and control-flow inspection.
- Register, memory, and watch inspection.

The central engineering goal is to make execution reversible and reproducible without coupling the CPU implementation to SDL2 or the graphical debugger.

---

## 2. Core design principles

The debugger follows these principles:

- Keep CPU execution separate from SDL2 and ImGui.
- Keep compatibility configuration separate from changing execution state.
- Make execution deterministic by preserving all execution-relevant state.
- Record input state alongside machine-state changes.
- Store differences between states rather than complete snapshots after every instruction.
- Allow history navigation without executing instructions again.
- Keep the implementation understandable and avoid unnecessary abstractions.
- Ensure UI inspection and navigation do not modify the actual CPU execution state.

### Main components

| Component | Responsibility |
|---|---|
| `cpu` | CHIP-8 CPU and instruction execution |
| `machine` | Deterministic execution, state serialization, history, and breakpoints |
| `disassembler` | Opcode decoding and control-flow analysis |
| `input` | CHIP-8 keypad input representation |
| `events` | SDL event handling and execution controls |
| `ui` | ImGui initialization, frame coordination, and rendering |
| `ui/` | Debugger panels and workspace tabs |

---

## 3. Deterministic execution

A deterministic emulator should produce the same machine state when given:

1. The same initial machine state.
2. The same instruction sequence.
3. The same input events.
4. The same timing and boundary events.
5. The same random-number generator state.

Random instructions must also be reproducible.

### RNG

PELIT uses a xorshift32 random-number generator.

- Its state is stored in `cpu.rng.state`.
- The RNG state is included in machine-state serialization.
- The RNG state is included in machine-state hashing.
- Restoring the RNG state allows subsequent random instructions to reproduce the same sequence.

This is important because restoring registers and memory without restoring the RNG would not reproduce the same execution.

### Deterministic history

The history system records state changes and input information.

Forward navigation through existing history does not execute the CPU instruction again. Instead, it reapplies the previously recorded changes.

This distinction allows the debugger to restore the exact state that was previously reached.

---

## 4. Execution model

Execution is divided into instruction steps and frame boundaries.

### `step()`

```cpp
bool step(
    CPU& cpu,
    std::uint32_t K,
    InputSample& sample,
    bool* instructionExecuted = nullptr
);
```

Responsibilities:

- Execute an instruction when the CPU is ready.
- Track retired instructions within the current frame.
- Check whether the frame instruction budget has been reached.
- Process a frame boundary when necessary.
- Report whether an instruction was actually executed through `instructionExecuted`.

The return value indicates whether a frame boundary was reached.

A call to `step()` does not necessarily execute an instruction. It may process a boundary instead.

### `boundary()`

Handles frame-level changes:

- Updates delay and sound timers.
- Marks the display as ready.
- Applies held-key state.
- Applies new keypress events.
- Processes pending FX0A key waits.
- Resets the frame instruction counter.

### `runFrame()`

Repeatedly calls `step()` until a frame boundary is reached.

### Blocked execution

Execution can be blocked by:

- A CPU fault.
- Waiting for a keypress.
- Waiting for a display update.

The blocked-state condition is:

```cpp
cpu.fault != CPUFault::None ||
cpu.waitingForKey ||
(cpu.drawWaiting && !cpu.drawReady)
```

Blocked execution is handled separately from normal instruction retirement.

---

## 5. Input representation

Input is represented using `InputSample`.

It contains:

- `held`: a 16-bit bitmask representing currently held keys.
- `pressed`: a 16-bit bitmask representing new keypress events.

Each bit represents one of the 16 CHIP-8 keys.

Held-key state and new keypress events are different:

- A held key remains active while physically pressed.
- A pressed event represents a new keydown event.

The boundary processes the input sample and consumes its pressed events.

### Input history

Each `StepRecord` stores:

- `inputBefore`
- `inputAfter`

This allows backward and forward navigation to restore both the machine state and the external input sample.

Without input restoration, replaying a machine state could produce different results when waiting for or responding to keypad input.

---

## 6. Machine-state representation

The debugger must capture all information required to restore execution.

The serialized execution state currently contains 6246 bytes.

| Component | Representation | Size |
|---|---|---:|
| V registers | 16 bytes | 16 bytes |
| Stack | 16 × 16-bit values | 32 bytes |
| I | 16-bit | 2 bytes |
| PC | 16-bit | 2 bytes |
| SP | 8-bit | 1 byte |
| Delay timer | 8-bit | 1 byte |
| Sound timer | 8-bit | 1 byte |
| Held keys | 16 boolean values | 16 bytes |
| Pressed keys | 16 boolean values | 16 bytes |
| Key-wait state | 4 bytes | 4 bytes |
| Display-wait state | 2 bytes | 2 bytes |
| CPU fault | 1 byte | 1 byte |
| Cycles in frame | 32-bit | 4 bytes |
| RNG state | 32-bit | 4 bytes |
| Display | 64 × 32 bytes | 2048 bytes |
| Memory | 4096 bytes | 4096 bytes |
| **Total** | | **6246 bytes** |

### Configuration versus execution state

Execution state is serialized.

Compatibility configuration, such as interpreter quirks, is not included because it represents machine configuration rather than changing execution state.

A restored state assumes the same relevant configuration remains active.

---

## 7. State hashing

`hashState()` calculates a 64-bit hash representing the current machine execution state.

The implementation uses FNV-1a.

### Purpose

- Detect whether two machine states differ.
- Verify serialization and restoration.
- Test deterministic execution.
- Validate reverse and forward history navigation.

The hash includes the same execution-state fields as serialization.

### Hash constants

- Offset basis: `14695981039346656037`
- Prime: `0x100000001b3`

Values are added to the hash byte by byte.

A hash is a fingerprint, not a replacement for the actual machine state. Hash collisions are theoretically possible.

---

## 8. State serialization

Serialization converts machine state into a sequence of bytes.

### `saveState()`

- Takes a constant reference to the CPU.
- Serializes its execution state.
- Returns an `mState`, implemented as a byte vector.
- Uses little-endian ordering for multi-byte values.

### `loadState()`

- Takes a CPU and a serialized state.
- Checks that the serialized state has the expected size.
- Reads values in the same order used by `saveState()`.
- Restores machine execution state.
- Returns false if the serialized size is invalid.

### Serialization helpers

- `append16()`: appends a 16-bit value.
- `append32()`: appends a 32-bit value.
- `read16()`: reads a 16-bit value.
- `read32()`: reads a 32-bit value.

These helpers are private to `machine.cpp` through an anonymous namespace.

### Important rule

The order of fields in `saveState()` and `loadState()` must always match.

Changing the serialized layout requires updating both functions and the expected state size.

---

## 9. Execution history

The debugger records changes caused by execution.

Instead of storing a complete 6246-byte state after every execution step, the implementation uses diff-based recording.

### `ByteChange`

A `ByteChange` represents one changed byte in the serialized machine state.

```cpp
struct ByteChange {
    std::uint16_t index = 0;
    std::uint8_t before = 0;
    std::uint8_t after = 0;
};
```

It stores:

- `index`: the position of the changed byte.
- `before`: the byte's value before execution.
- `after`: the byte's value after execution.

Storing both values allows the same change to be applied in either direction.

### `StepRecord`

A `StepRecord` represents the state changes associated with one execution step.

```cpp
struct StepRecord {
    std::vector<ByteChange> changes;
    std::vector<std::uint16_t> memoryWrites;
    bool instructionExecuted = false;

    InputSample inputBefore;
    InputSample inputAfter;
};
```

It stores:

- Changed serialized-state bytes.
- Memory addresses written during the instruction.
- Whether an instruction was executed.
- Input state before execution.
- Input state after execution.

A record may represent an instruction step or a boundary-only step.

The `memoryWrites` field also allows memory-write breakpoint information to be restored during forward history navigation.

### `compareStates()`

Compares two serialized machine states.

The function:

1. Receives the state before execution.
2. Receives the state after execution.
3. Compares their bytes.
4. Creates a `ByteChange` for every differing byte.
5. Returns the resulting `StepRecord`.

Unchanged bytes are not stored.

### `recordStep()`

Records a new execution step.

The process:

1. Saves the input sample before execution.
2. Captures the machine state using `saveState()`.
3. Executes through `step()`.
4. Captures the machine state again.
5. Compares the before and after states.
6. Stores the instruction-execution result.
7. Stores memory-write information when an instruction executes.
8. Stores the input samples before and after execution.
9. Appends the record when execution, input, or machine state changes.

If no instruction executes and nothing changes, an unnecessary empty record is not added.

When recording new execution from an earlier history position, the old future is discarded before the new record is appended.

The function returns whether a frame boundary was reached.

---

## 10. History management

History is represented by the `History` structure.

```cpp
constexpr std::size_t HISTORY_LIMIT = 10000;

struct History {
    std::deque<StepRecord> records;
    std::size_t cursor = 0;
};
```

### History cursor

The cursor represents the number of records currently applied.

For example:

```text
records.size() = 100
cursor         = 100
```

The machine is at the live history head.

After stepping backward:

```text
records.size() = 100
cursor         = 99
```

One record is available to replay.

The cursor therefore identifies the next record to replay.

### `stepBack()`

Moves backward by one recorded execution step.

The process:

1. Checks whether a previous record exists.
2. Gets the record immediately before the cursor.
3. Applies each changed byte's `before` value.
4. Restores `inputBefore`.
5. Decrements the cursor.
6. Clears transient memory-write information.

This restores the previous machine state without executing the CPU instruction again.

### `stepForward()`

Moves forward through an existing history record.

The process:

1. Checks whether a future record exists.
2. Gets the record at the current cursor.
3. Applies each changed byte's `after` value.
4. Restores `inputAfter`.
5. Restores the record's memory-write information.
6. Increments the cursor.

This reproduces the previously recorded machine state.

### Branching

Recording new execution from an earlier history position must discard the old future.

For example:

```text
Original history:

A -> B -> C -> D -> E

Rewind to:

A -> B -> C

Record new execution:

A -> B -> C -> X
```

`recordStep()` handles this by erasing records from the current cursor to the end before appending the new record.

This prevents conflicting futures from existing in the same linear history.

The forward-step control replays existing future records first. It does not force a branch.

### Bounded history

The history is limited to 10,000 records.

When a new record causes the limit to be exceeded:

1. The oldest record is removed.
2. The history cursor is decremented.
3. The remaining records retain their relative order.

This creates a sliding window of recent execution history.

---

## 11. Deterministic replay and history navigation

There are two related but different concepts.

### Recorded history replay

This is implemented.

- Previously recorded changes are stored in `StepRecord`.
- `stepBack()` applies previous values.
- `stepForward()` applies subsequent values.
- Input samples are restored alongside machine state.
- Forward navigation does not execute CPU instructions again.

This allows exact navigation through already recorded execution.

### Full execution-session replay

This is not implemented.

A complete replay system would reproduce an entire execution session from its initial conditions.

It would require:

- Initial machine state.
- Initial RNG state.
- Recorded input samples.
- Consistent execution and boundary ordering.
- A defined replay file format.
- Saving and loading replay data.

The existing history system provides a foundation for this, but replay-file saving and loading remain future work.

### Timing considerations

State-affecting frame-boundary changes, such as timer updates and frame counters, are included in machine-state differences.

Runtime wall-clock scheduling and frame pacing are separate from recorded state.

A future replay-file implementation will need to define how timing and boundary events are reproduced.

---

## 12. Disassembler

The debugger includes a CHIP-8 disassembler.

### Implementation

- `disassembler.hpp` and `disassembler.cpp`.
- `disassemble()` converts CHIP-8 opcodes into readable instruction strings.
- Uppercase hexadecimal formatting and zero-padded opcode values.
- Register formatting from `V0` through `VF`.
- Invalid-opcode formatting.
- Compatibility-quirk annotations where instruction behaviour depends on the selected preset.

### Control-flow analysis

`getControlFlow()` returns a `ControlFlowInfo` describing the control-flow behaviour of an instruction.

Supported categories:

- `None`
- `Jump`
- `Call`
- `ConditionalSkip`
- `DynamicJump`

The returned information can include:

- A static target address.
- The next sequential address.
- The address reached after a conditional skip.

Dynamic jumps are identified separately because their destination depends on register state.

### Examples of annotations

- Display drawing behaviour: `[WAIT]`, `[wrap]` or `[clip]`.
- Logic instructions: `[VF=0]`.
- Jump behaviour: `JP V0` or `JP VX`.
- Load/store behaviour: `[I+=N]`.

### Testing

The disassembler test suite covers:

- Instruction decoding.
- Invalid opcodes.
- Compatibility quirks.
- Formatting.
- Register notation.
- Control-flow classification.

The latest development test count recorded for this suite is 338 passing tests.

---

## 13. Breakpoint system

Breakpoints are managed by the `Breakpoints` structure.

```cpp
struct Breakpoints {
    std::vector<std::uint16_t> addresses;
    std::vector<BPCondition> conditions;
    std::vector<std::uint16_t> memoryWriteAddresses;
};
```

The system supports three related forms of breakpoint behaviour.

### Instruction breakpoints

An instruction breakpoint pauses execution when the CPU reaches a selected address.

Functions:

- `addBreakpoint()`
- `removeBreakpoint()`
- `hasBreakpoint()`

Duplicate addresses are not added.

Removing an instruction breakpoint also clears its associated condition.

### Conditional breakpoints

A conditional breakpoint associates a comparison condition with an instruction address.

```cpp
enum class ConditionOperator {
    Equal,
    NotEqual,
    Less,
    Greater,
    LessEqual,
    GreaterEqual
};

struct BPCondition {
    std::uint16_t address = 0;
    std::uint8_t registerIndex = 0;
    ConditionOperator operation = ConditionOperator::Equal;
    std::uint16_t value = 0;
};
```

Supported comparison operators:

| Operator | Meaning |
|---|---|
| `==` | Equal |
| `!=` | Not equal |
| `<` | Less than |
| `>` | Greater than |
| `<=` | Less than or equal |
| `>=` | Greater than or equal |

The condition can reference:

- `V0` through `VF`.
- `I`.
- `PC`.
- `SP`.
- Delay timer.
- Sound timer.

Functions:

- `setBreakpointCondition()`
- `clearBreakpointCondition()`
- `breakpointMatches()`

Setting a condition ensures that an instruction breakpoint exists at the corresponding address.

A condition replaces any existing condition at that address.

An unconditional breakpoint has no associated condition.

### Memory-write breakpoints

Memory-write breakpoints pause execution when a selected memory address is written.

Functions:

- `addMemoryWriteBreakpoint()`
- `removeMemoryWriteBreakpoint()`
- `hasMemoryWriteBreakpoint()`
- `memoryWriteBreakpointMatches()`

Memory-write breakpoint addresses are checked against the CPU's recorded `memoryWrites` list.

The implementation records write addresses independently of whether the written value actually changed. Consequently, writing the same value to a watched address can still trigger a breakpoint.

If multiple watched addresses are written during one instruction, the first matching address is returned by `memoryWriteBreakpointMatches()`.

### Runtime behaviour

The runtime integrates breakpoint checks with instruction execution.

The debugger can pause before executing an instruction at a matching instruction breakpoint.

A one-time skip mechanism allows execution to resume from the breakpoint without immediately stopping at the same address again.

Memory-write breakpoints are checked against the memory writes produced by execution.

---

## 14. Runtime integration

The execution-history and breakpoint systems are integrated into the emulator's main runtime loop.

### Normal execution

- The main loop uses a frame accumulator for 60 Hz frame pacing.
- During normal execution, it repeatedly calls `recordStep()` until a frame boundary is reached.
- Each recorded execution step becomes part of history.
- The history cursor advances as new records are created.

### Manual stepping

Manual stepping is controlled through `EventControls`.

The controls include:

- `isPaused`
- `resetRequested`
- `stepBackRequested`
- `stepForwardRequested`
- `instructionsPerSecond`

When stepping backward, the runtime restores the previous record.

When stepping forward:

- If the cursor is behind the live history head, `stepForward()` replays the existing record.
- If the cursor is at the live history head, `recordStep()` executes and records a new step.

Manual stepping pauses normal execution.

The frame accumulator is reset after manual navigation to prevent unwanted automatic execution immediately afterward.

### Execution speed

The runtime supports configurable instructions per second.

The execution speed is adjustable through the graphical execution controls and keyboard shortcuts.

### Keyboard controls

| Key | Action |
|---|---|
| `P` | Pause / Resume |
| `[` | Step backward |
| `]` | Step forward |
| `Backspace` | Reset the emulator |
| `-` | Decrease execution speed |
| `=` | Increase execution speed |

---

## 15. Graphical debugger interface

The graphical debugger uses Dear ImGui with the SDL2 platform and SDL_Renderer2 renderer backends.

The interface is organized into static panels, a workspace containing debugger tabs, and execution controls.

### Static panels

The main interface contains:

- Header with PELIT branding, selected preset, and execution status.
- CHIP-8 display.
- Current Instruction panel.
- Register panel.
- Timers and Stack panel.

### Workspace tabs

The workspace contains four tabs.

#### Watch

The Watch tab allows monitoring selected registers and memory addresses.

It supports:

- Adding watch entries.
- Displaying current values.
- Displaying previous values.
- Highlighting recently changed values.
- Monitoring general-purpose registers and special registers.
- Monitoring individual memory addresses.
- Removing watch entries.

Watch state is maintained separately from the CPU.

#### Disassembly

The Disassembly tab displays decoded instructions from the loaded ROM.

It includes:

- Address.
- Opcode.
- Decoded instruction.
- Breakpoint gutter.
- Control-flow information.
- Current execution-PC highlighting.

It supports:

- Selecting an instruction address.
- Double-clicking an instruction to inspect it.
- Toggling instruction breakpoints.
- Configuring conditional breakpoints.
- Inspecting control-flow destinations.
- Automatic scrolling to the current execution PC after paused stepping.

#### Registers

The Registers tab displays:

- General-purpose registers `V0` through `VF`.
- Special registers `I`, `PC`, and `SP`.
- Delay and sound timers.
- Stack entries.

Recently changed register values receive temporary visual highlighting.

Register tracking is shared with the static Registers panel.

#### Memory

The Memory tab supports three views:

- All Memory.
- ROM.
- Interpreter.

It includes:

- Navigation to the current PC.
- Navigation to the current I register.
- Memory-byte selection.
- Selected-byte inspection.
- Hexadecimal, decimal, binary, and character representations.
- Memory-write breakpoint management.
- Visual highlighting of recently modified memory addresses.

The selected memory address is UI inspection state and does not alter CPU execution.

### UI state separation

The UI maintains separate state for:

- Selected disassembly address.
- Inspected instruction address.
- Actual CPU program counter.
- Selected memory address.
- Register-change tracking.
- Watch entries.
- Memory highlights.
- Disassembly navigation.

Selecting an instruction or memory byte does not modify the CPU's actual execution state.

### History feedback

The Memory tab highlights addresses affected by recent history navigation.

When the history cursor moves forward or backward, the UI identifies the corresponding `StepRecord` and highlights the addresses whose serialized-state positions correspond to memory.

Highlights fade after a short period.

---

## 16. Testing and validation

PELIT contains separate test executables for the CPU, RNG, machine-state/history, disassembler, and breakpoint systems.

### Test executables

| Test executable | Coverage |
|---|---|
| `chip8_tests` | CPU instruction execution and emulator behaviour |
| `xorshift_tests` | Xorshift32 random-number generation |
| `hash_tests` | State hashing, serialization, restoration, and history |
| `disassembler_tests` | Instruction decoding and control-flow analysis |
| `breakpoint_tests` | Instruction, conditional, and memory-write breakpoints |

Run the tests individually:

```bash
./build/chip8_tests.exe
./build/xorshift_tests.exe
./build/hash_tests.exe
./build/disassembler_tests.exe
./build/breakpoint_tests.exe
```

Or use CTest:

```bash
ctest --test-dir build --output-on-failure
```

### History test ROM

A dedicated deterministic test ROM is available at:

```text
roms/history_test.ch8
```

The ROM is 36 bytes long.

It exercises:

- Register updates.
- Conditional skips.
- Jumps.
- Memory writes.

It does not depend on keyboard input, random instructions, sound, drawing, or gameplay events.

Example launch command:

```bash
./build/chip8.exe roms/history_test.ch8 --preset chip48 --seed 1
```

### Manual history validation

The test ROM was used to validate the history system during actual emulator execution.

The following were verified:

1. Run the ROM and build execution history.
2. Step backward through multiple records.
3. Record the resulting state hashes.
4. Step forward through the same records.
5. Confirm that the corresponding hashes match exactly.
6. Continue execution from the live history head.
7. Rewind and replay existing future records.
8. Unpause and verify that normal execution continues.

Backward and forward state hashes matched, demonstrating that recorded states were restored correctly.

### CHIP-8 compatibility testing

PELIT has also been tested with the Timendus CHIP-8 test suite.

Verified tests include:

- IBM Logo.
- Corax+ Opcode Test.
- Flags Test.
- Quirks Test.
- Keypad Test.
- Sound Test.

Real-game testing has included Pong, Space Invaders, Tetris, and Breakout.

---

## 17. Important implementation rules

- Do not put SDL dependencies into CPU or machine-state logic.
- Keep execution state separate from compatibility configuration.
- Include every execution-relevant field in both hashing and serialization.
- Keep serialization and deserialization field order identical.
- Preserve RNG state when restoring execution.
- Store both before-values and after-values for changed bytes.
- Restore input samples when navigating history.
- Preserve future history when simply stepping backward.
- Discard future history when recording new execution from an earlier position.
- Adjust the cursor when evicting the oldest history record.
- Preserve memory-write information when replaying records.
- Test restoration by comparing hashes before and after navigation.
- Keep disassembly inspection separate from the CPU's actual execution state.
- UI navigation must not modify `cpu.pc`.
- Keep shared UI tracking state separate from individual tab rendering.

---

## 18. Current implementation status

### Implemented

**Execution**
- `InputSample` with held and pressed bitmasks.
- `boundary()`.
- `step()`.
- `runFrame()`.
- Blocked execution handling.

**Machine-state management**
- Machine-state hashing using FNV-1a.
- Machine-state serialization and restoration.
- Little-endian byte encoding.
- Invalid serialized-size rejection.
- Deterministic RNG-state preservation.

**Execution history**
- `ByteChange`.
- `StepRecord`.
- `compareStates()`.
- `recordStep()`.
- `History` and cursor management.
- Reverse stepping.
- Forward history replay.
- Input-state restoration.
- Memory-write information recording.
- Future-history truncation when recording from an earlier position.
- Bounded history with oldest-record eviction.

**Breakpoint system**
- Unconditional instruction breakpoints.
- Conditional breakpoints.
- Register-based comparison conditions.
- Memory-write breakpoints.
- Runtime breakpoint checks.
- One-time breakpoint skipping when resuming from an instruction breakpoint.

**Disassembler**
- CHIP-8 opcode decoding.
- Invalid-opcode formatting.
- Compatibility-quirk annotations.
- Control-flow classification.
- Jump, call, conditional-skip, and dynamic-jump information.

**Graphical debugger**
- Dear ImGui integrated with SDL2.
- Modular UI panels and workspace tabs.
- Watch tab.
- Disassembly tab.
- Registers tab.
- Memory tab.
- Current Instruction panel.
- Register and stack inspection.
- Memory inspection and memory-write breakpoint management.
- Conditional breakpoint configuration.
- Execution controls.
- History navigation feedback.
- Register and memory change highlighting.

**Presentation**
- Custom PELIT splash screen.
- CPU fault screen.
- Dark purple/black visual theme.
- Animated splash equaliser.

### Remaining limitations

- Full execution-session replay is not implemented.
- Replay-file saving and loading are not implemented.
- Full Super-CHIP and XO-CHIP support is not implemented.
- The `schip` preset remains an alias for `chip48`.

---


## Project status

**PELIT Debugger — Implemented and tested.**

The deterministic execution foundation, machine-state hashing, serialization, restoration, diff-based history, reverse stepping, forward replay, breakpoint backend, disassembler, and graphical debugger interface are implemented.

The debugger provides four workspace tabs: Watch, Disassembly, Registers, and Memory.

Full execution-session replay and replay-file support remain possible future extensions.
