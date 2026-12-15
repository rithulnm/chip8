# PELIT Debugger Notes

## 1. Purpose

The PELIT debugger extends the existing CHIP-8 emulator with the ability to inspect and navigate machine execution.

The main goals are:

- Execute one instruction at a time.
- Pause and resume execution.
- Inspect machine state.
- Set breakpoints.
- Move backward and forward through execution history.
- Restore previous machine states.
- Replay recorded execution deterministically.
- Save and reproduce execution sessions.

The main technical focus is deterministic execution and reverse execution, not just a debugging interface.

---

## 2. Core design principles

- Keep the existing CPU implementation largely independent of the debugger.
- Keep CPU execution separate from SDL and the debugging interface.
- Make execution deterministic so the same initial state and inputs produce the same results.
- Preserve input state as part of execution history.
- Capture state changes caused by instructions and frame boundaries.
- Prefer storing state differences over complete snapshots after every instruction.
- Introduce full snapshots only if history navigation becomes too slow.
- Keep the architecture simple enough to understand and maintain.

---

## 3. Deterministic execution

A deterministic emulator should produce the same machine state when given:

1. The same initial machine state.
2. The same sequence of instructions.
3. The same input events.
4. The same timing and boundary events.
5. The same random-number generator state.

Random instructions must also be reproducible.

### RNG

- The emulator uses a xorshift32 random-number generator.
- Its state is stored in `cpu.rng.state`.
- The RNG state is included in machine-state hashing and serialization.
- Restoring the RNG state allows subsequent random instructions to reproduce the same sequence.

### Deterministic history

The history system records state changes and input information so that previously recorded execution can be restored.

Forward navigation through existing history does not execute the CPU instruction again. Instead, it reapplies the changes stored in the corresponding `StepRecord`.

This distinction ensures that replaying an existing history record restores the exact previously recorded state.

---

## 4. Execution model

Execution is divided into instruction steps and frame boundaries.

### `step()`

- Executes one instruction when the CPU is ready.
- Tracks retired instructions within the current frame.
- Checks whether the frame has reached its instruction budget.
- Processes a boundary when necessary.
- Returns whether a boundary was reached.
- Reports whether an instruction was actually executed through the optional `instructionExecuted` parameter.

A call to `step()` does not necessarily execute an instruction. It may process a frame boundary instead.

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

The current blocked-state check is based on:

```cpp
cpu.fault != CPUFault::None ||
cpu.waitingForKey ||
(cpu.drawWaiting && !cpu.drawReady)
```

Blocked execution is handled separately from normal instruction retirement.

---

## 5. Input representation

Input is represented using the `inputSample` structure.

It contains:

- `held`: a 16-bit bitmask representing currently held keys.
- `pressed`: a 16-bit bitmask representing new keypress events.

Each bit represents one of the 16 CHIP-8 keys.

Held-key state and new keypress events are different:

- A held key remains active while physically pressed.
- A pressed event represents a new keydown event.

This distinction is important for reproducing input during replay.

The boundary processes the input sample and consumes its pressed events.

### Input history

Each `StepRecord` stores:

- `inputBefore`: the input sample before execution.
- `inputAfter`: the input sample after execution.

This allows backward and forward navigation to restore both the machine state and the external input sample.

---

## 6. Machine-state representation

The debugger needs to capture all information required to restore execution exactly.

The serialized execution state currently includes:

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

Configuration such as compatibility quirks is not included because it is machine configuration rather than changing execution state.

A restored state assumes the same relevant configuration is still active.

---

## 7. State hashing

`hashState()` calculates a 64-bit hash representing the current machine execution state.

The implementation uses the FNV-1a hashing algorithm.

### Purpose

- Detect whether two machine states differ.
- Verify that serialization and restoration work correctly.
- Test deterministic execution.
- Validate reverse and forward history navigation.

The hash includes the same execution-state fields as serialization.

### Hash implementation

The FNV-1a implementation uses:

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
- Reads the values in the same order used by `saveState()`.
- Restores the machine execution state.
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

### `byteChange`

A `byteChange` represents one changed byte in the serialized machine state.

```cpp
struct byteChange {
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

A `StepRecord` represents the state changes associated with one call to the execution system.

```cpp
struct StepRecord {
    std::vector<byteChange> changes;
    bool instructionExecuted = false;

    inputSample inputBefore;
    inputSample inputAfter;
};
```

It stores:

- All changed bytes.
- Whether an instruction was executed.
- The input sample before execution.
- The input sample after execution.

A record may represent an instruction step or a boundary-only step.

### `compareStates()`

Compares two serialized machine states.

The function:

1. Receives the state before execution.
2. Receives the state after execution.
3. Compares their bytes.
4. Creates a `byteChange` for every differing byte.
5. Returns the resulting `StepRecord`.

Unchanged bytes are not stored.

### `recordStep()`

Records a new execution step.

The process is:

1. Save the input sample before execution.
2. Capture the machine state using `saveState()`.
3. Execute through `step()`.
4. Capture the machine state again.
5. Compare the before and after states.
6. Store the instruction-execution result.
7. Store the input samples before and after execution.
8. Append the resulting record to history when there is an execution, input or state change.

If no instruction executes and nothing changes, an unnecessary empty record is not added.

The function returns whether a frame boundary was reached.

---

## 10. History management

History is represented by the `History` structure.

```cpp
constexpr std::size_t HISTORY_LIMIT = 10000;

struct History {
    std::vector<StepRecord> records;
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

This restores the previous machine state without executing the CPU instruction again.

### `stepForward()`

Moves forward through an existing history record.

The process:

1. Checks whether a future record exists.
2. Gets the record at the current cursor.
3. Applies each changed byte's `after` value.
4. Restores `inputAfter`.
5. Increments the cursor.

This reproduces the exact previously recorded machine state.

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

This prevents two conflicting futures from existing in the same linear history.

The current keyboard forward-step control replays existing future records first. It does not force a branch.

### Bounded history

The history is limited to 10,000 records.

When a new record causes the limit to be exceeded:

1. The oldest record is removed.
2. The history cursor is decremented.
3. The remaining records retain their relative order.

At the live head, the history stays at 10,000 records while older history is continuously discarded.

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
- Forward navigation does not execute the CPU instructions again.

This allows exact navigation through already recorded execution.

### Full execution-session replay

This is not yet implemented.

A replay system should eventually reproduce an entire execution session from its initial conditions.

It will require:

- Initial machine state.
- Initial RNG state.
- Recorded input samples.
- Consistent execution and boundary ordering.
- A defined replay file format.

The history system provides a foundation for this, but saving and loading replay files remains future work.

### Timing considerations

State-affecting frame-boundary changes, such as timer updates and frame counters, are included in the machine-state differences.

The runtime's wall-clock scheduling and frame pacing are separate from the recorded state. A future replay-file implementation will need to define how timing and boundary events are reproduced.

---

## 12. Disassembler

The debugger includes a CHIP-8 disassembler.

### Implementation

- Added `disassembler.hpp` and `disassembler.cpp`.
- Implemented `disassemble()` to convert CHIP-8 opcodes into readable instruction strings.
- Added uppercase hexadecimal formatting and zero-padded opcode values.
- Added register formatting from `V0` through `VF`.
- Added invalid-opcode formatting.
- Included compatibility-quirk annotations where instruction behaviour depends on the selected preset.

### Examples of annotations

- Display drawing behaviour: `[WAIT]`, `[wrap]` or `[clip]`.
- Logic instructions: `[VF=0]`.
- Jump behaviour: `JP V0` or `JP VX`.
- Load/store behaviour: `[I+=N]`.

### Testing

All 323 disassembler tests passed.

---

## 13. Runtime integration

The execution-history system is integrated into the emulator's main runtime loop.

### Normal execution

- The main loop uses a frame accumulator to maintain 60 Hz frame pacing.
- During normal execution, it repeatedly calls `recordStep()` until a frame boundary is reached.
- Each recorded execution step becomes part of the history.
- The history cursor advances as new records are created.

### Manual stepping

Two request flags communicate manual stepping events from the platform layer to `main.cpp`:

- `stepBackRequested`
- `stepForwardRequested`

Manual stepping pauses normal execution.

When stepping forward:

- If the cursor is behind the live history head, `stepForward()` replays the existing record.
- If the cursor is at the live history head, `recordStep()` executes and records a new step.

After manual navigation, the frame accumulator is reset to prevent unwanted automatic execution immediately afterward.

### Current keyboard controls

| Key | Action |
|---|---|
| `P` | Pause / Resume |
| `[` | Step backward |
| `]` | Step forward |
| `Backspace` | Reset the emulator |
| `-` / `=` | Decrease / Increase execution speed |

### Debug output

The runtime and debugger can expose:

- Current program counter.
- Current opcode.
- Disassembled instruction.
- Machine-state hash.
- History cursor and record count.

These values are available through the graphical debugger. Console output can still be used for development and testing.

---

## 14. Testing and validation

### Automated tests

The machine-state and history tests cover:

- Identical machine states.
- Register changes.
- Multi-byte state changes.
- RNG-state changes.
- Save/load restoration.
- Invalid serialized-state sizes.
- Backward and forward history navigation.
- History branching.
- Input restoration.
- History-limit enforcement.
- Replay after oldest-record eviction.
- Continued execution after eviction.
- Branching after eviction.

All 18 hash and history tests passed.

All 323 disassembler tests passed.

The breakpoint test suite contains 25 passing tests.

### Manual history test ROM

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

It does not depend on keyboard input, random instructions, sound, drawing or gameplay events.

Example launch command:

```powershell
./build/chip8 roms/history_test.ch8 --preset chip48 --seed 1
```

### Manual validation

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

The backward and forward state hashes matched, demonstrating that recorded states were restored correctly.

---

## 15. Important implementation rules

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
- Test restoration by comparing hashes before and after navigation.
- Avoid adding snapshots or abstractions before there is a demonstrated need.
- Keep disassembly inspection separate from the CPU's actual execution state.
- UI navigation must not modify `cpu.pc` unless an explicit execution-control operation is performed.

---

## 16. Current implementation status

### Implemented

**Execution**
- `inputSample` with held and pressed bitmasks.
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
- `byteChange`.
- `StepRecord`.
- `compareStates()`.
- `recordStep()`.
- `History` and cursor management.
- Reverse stepping.
- Forward history replay.
- Input-state restoration.
- Future-history truncation when recording from an earlier position.
- Bounded history with oldest-record eviction (10,000 records).

**Debugging support**
- CHIP-8 disassembler with compatibility-quirk annotations.
- Manual backward and forward stepping.
- Pause and resume integration.
- Console-based PC, opcode, disassembly and hash output.
- Deterministic history test ROM.
- Breakpoint storage through `Breakpoints`.
- `addBreakpoint()`, `removeBreakpoint()` and `hasBreakpoint()`.
- Runtime breakpoint checks that pause before executing the instruction at the breakpoint.
- One-time breakpoint skipping when resuming from a breakpoint.
- Automated breakpoint tests (25 passed).

**Graphical debugger interface**
- Dear ImGui integrated as a Git submodule.
- SDL2 platform and SDL_Renderer2 renderer backends integrated.
- Main debugger layout with header, CHIP-8 display, live information panels, workspace and execution controls.
- Existing 640x320 CHIP-8 display retained.
- Current-instruction panel with PC, opcode and disassembly.
- Live V-register, PC, I, timer and stack inspection.
- Disassembly, Registers and Memory workspace tabs.
- Disassembly listing with breakpoint gutter and current execution-PC highlighting.
- UI breakpoint toggling connected to the breakpoint backend.
- Register inspector for general registers, special registers, timers and stack.
- Memory inspector with All Memory, ROM and Interpreter views, PC/I navigation and selected-byte details.
- Continue/Pause, Step Back, Step Forward and Reset controls.
- Execution-speed controls and history cursor/record-count display.
- UI history access uses a const reference; the interface displays history state without directly mutating the history records.

**Disassembly navigation and inspection**
- Separate `cpu.pc`, `selectedAddress` and `inspectedPC` state.
- Selecting a disassembly row does not change the CPU's execution PC.
- Double-clicking an instruction allows inspection at that address.
- The Current Instruction panel displays the inspected instruction.
- A Follow PC control restores automatic inspection of the live execution PC.
- The inspected opcode is refreshed from memory.
- Disassembly automatically scrolls to the current execution PC after paused forward or backward stepping.
- Automatic scrolling does not continuously override manual navigation or inspection.

**Screen presentation**
- Custom PELIT splash screen with title, subtitle, description and animated pixel equaliser.
- CPU fault screen with matching dark visual theme, panel styling and fault information.
- SDL logical-size handling is restored before rendering the ImGui interface.
- Splash rendering explicitly presents its frame to avoid a black startup screen.
- The debugger display scale remains unchanged.

### Not yet implemented or unfinished

- Full execution-session replay and replay-file saving/loading.
- Dedicated force-new-branch control.
- More advanced disassembly navigation, such as useful navigation through control-flow destinations.
- Responsive layout behaviour has not yet been completed.
- Final regression testing and committing the current UI milestone.

---

## 17. Current interface design and state

The current interface uses a dark purple/black visual theme.

### Layout

- Header with PELIT branding, debugger label, selected preset and running/paused status.
- CHIP-8 display on the left.
- Current instruction and live CPU information on the right.
- Bottom workspace with Disassembly, Registers and Memory tabs.
- Execution controls along the bottom, including history position and execution speed.

### Disassembly design

- The listing shows breakpoint gutter, address, opcode and decoded instruction.
- The current execution PC is highlighted.
- Breakpoints can be toggled from the gutter.
- The selected disassembly address is separate from `cpu.pc`.
- Double-clicking an instruction changes the inspection address without changing machine execution.
- Follow PC returns inspection to the live execution PC.
- Stepping backward or forward while paused automatically scrolls the current execution PC into view.
- Manual inspection remains independent of automatic execution-PC scrolling.

### Memory design

- Supports All Memory, ROM and Interpreter views.
- Includes navigation to the current PC and I register.
- Selecting a byte displays its address and hexadecimal, decimal, binary and character representations.

### Splash screen

- Uses the same dark visual identity as the debugger.
- Displays PELIT branding, a short emulator description and an animated pixel equaliser.
- The composition and animation have been visually reviewed.
- An experimental glitch effect was discarded in favour of the cleaner presentation.

### CPU fault screen

- Uses a dark background and matching panel design.
- Displays a clear CPU FAULT heading, the fault message and reset instructions.
- Uses purple accent lines and consistent spacing.
- Restores the renderer's logical size before handing rendering back to ImGui.

### Current UI state

The main debugger interface, inspection navigation, history navigation feedback, splash screen and CPU fault screen are implemented.

The current focus is regression testing the complete interface, making any final refinements that are actually needed, and committing the UI milestone.

---

## 18. Next development stage

**Validate and commit the current UI milestone, then continue improving debugger navigation.**

1. Build the project and run the relevant automated tests.
2. Manually check the splash screen, CPU fault screen and debugger interface.
3. Verify Follow PC, double-click inspection and automatic scrolling after stepping.
4. Verify breakpoint behaviour alongside stepping and history navigation.
5. Commit the completed UI milestone.
6. Continue with useful disassembly navigation, including control-flow destinations where appropriate.

After the UI milestone, future work can include replay-file saving/loading and a defined full-session replay format.

---

## Project status

**PELIT CHIP-8 v1.0**
- Complete.
- Core emulator, compatibility behaviour, runtime controls, audio, graphics, fault handling and game testing are finished.

**PELIT Debugger**
- Deterministic execution foundation implemented.
- Machine-state hashing, serialization and restoration implemented and tested.
- Diff-based execution history implemented.
- Reverse stepping and forward history replay implemented and tested.
- Bounded history implemented and tested.
- Disassembler implemented (323 tests passed).
- Runtime stepping controls integrated.
- Breakpoint backend and runtime integration implemented (25 tests passed).
- Dear ImGui debugger interface integrated with SDL2.
- Main inspection panels, memory/register views, breakpoint gutter and execution/history controls integrated.
- Disassembly inspection and Follow PC behaviour implemented.
- Automatic disassembly scrolling after paused history navigation implemented.
- Splash screen and CPU fault screen polished.
- Current focus: final regression testing and committing the UI milestone, followed by further disassembly navigation improvements.