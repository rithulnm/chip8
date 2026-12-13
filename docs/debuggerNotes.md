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
- Replay execution deterministically.
- Save and reproduce execution sessions.

The main technical focus is deterministic execution and reverse execution, not just a debugging interface.

---

## 2. Core design principles

- Keep the existing CPU implementation largely independent of the debugger.
- Keep CPU execution separate from SDL and the debugging interface.
- Make execution deterministic so the same initial state and inputs produce the same results.
- Record input and timing changes as part of execution history.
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

---

## 4. Execution model

Execution is divided into instruction steps and frame boundaries.

### `step()`

- Executes one instruction when the CPU is ready.
- Tracks retired instructions within the current frame.
- Checks whether the frame has reached its instruction budget.
- Processes a boundary when necessary.
- Returns whether a boundary was reached.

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

Blocked execution is handled separately from normal instruction retirement.

---

## 5. Input representation

Input is represented using the `inputSample` structure.

It contains:

- `held`: bitmask representing currently held keys.
- `pressed`: bitmask representing new keypress events.

Each bit represents one of the 16 CHIP-8 keys.

Held-key state and new keypress events are different:

- A held key remains active while physically pressed.
- A pressed event represents a new keydown event.

This distinction is important for reproducing input during replay.

The boundary processes the input sample and consumes its pressed events.

---

## 6. Machine-state representation

The debugger needs to capture all information required to restore execution exactly.

The serialized execution state currently includes:

| Component | Representation |
|---|---|
| V registers | 16 bytes |
| Stack | 16 × 16-bit values |
| I | 16-bit |
| PC | 16-bit |
| SP | 8-bit |
| Delay timer | 8-bit |
| Sound timer | 8-bit |
| Held keys | 16 boolean values |
| Pressed keys | 16 boolean values |
| Key-wait state | 4 bytes |
| Display-wait state | 2 bytes |
| CPU fault | 1 byte |
| Cycles in frame | 32-bit |
| RNG state | 32-bit |
| Display | 64 × 32 bytes |
| Memory | 4096 bytes |

Total serialized size: **6246 bytes**.

### Configuration versus execution state

Execution state is serialized.

Configuration such as compatibility quirks is not included because it is machine configuration rather than changing execution state.

A restored state assumes the same relevant configuration is still active.

---

## 7. State hashing

`hashState()` calculates a 64-bit hash representing the current machine execution state.

The implementation uses the FNV-1a hashing approach.

### Purpose

- Detect whether two machine states differ.
- Verify that serialization and restoration work correctly.
- Help test deterministic execution.
- Later, help validate replay and history navigation.

The hash includes the same execution-state fields as serialization.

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

## 9. Execution history: planned architecture

The debugger will record changes caused by execution.

Instead of storing a complete 6246-byte state after every instruction, the initial approach is diff-based recording.

### Planned `StepRecord`

A record will represent the changes associated with an execution step.

The intended process:

1. Capture the machine state before execution.
2. Execute one instruction.
3. Capture the machine state after execution.
4. Compare the two states.
5. Store only the bytes that changed.

The record must eventually contain enough information to reverse and reapply the changes.

### Forward execution

Apply the recorded after-values.

### Reverse execution

Apply the recorded before-values.

### History management

- Maintain a bounded execution history.
- Allow backward and forward navigation.
- Preserve the information required to restore execution.
- Consider periodic snapshots only if they become necessary for performance.

This section describes the planned architecture, not a completed implementation.

---

## 10. Deterministic replay: planned

Replay should reproduce a recorded execution session.

It will require:

- Initial machine state.
- Initial RNG state.
- Recorded input samples.
- Recorded boundary and timing events.
- A consistent execution order.

The replay system should be able to reproduce the same machine state from the same initial conditions and recorded events.

Replay file format and implementation are not yet finalised.

---

## 11. Current implementation status

### Implemented

- `inputSample` with held and pressed bitmasks.
- `boundary()`.
- `step()`.
- `runFrame()`.
- Blocked execution handling.
- Machine-state hashing.
- Machine-state serialization.
- Machine-state restoration.
- Little-endian byte encoding.
- Invalid serialized-size rejection.
- Tests for hashing and save/load.

### Not yet implemented

- Diff-based `StepRecord`.
- Execution-history storage.
- Reverse stepping.
- Forward history navigation.
- Bounded history.
- Breakpoints and disassembly.
- SDL debugging interface.
- Replay file saving and loading.

---

## 12. Important implementation rules

- Do not put SDL dependencies into CPU or machine-state logic.
- Keep execution state separate from compatibility configuration.
- Include every execution-relevant field in both hashing and serialization.
- Keep serialization and deserialization field order identical.
- Preserve RNG state when restoring execution.
- Record input and boundary events so replay can reproduce them.
- Test restoration by comparing hashes before and after a save/load round trip.
- Avoid adding snapshots or abstractions before there is a demonstrated need.

---

## 13. Next development stage

**Execution-history recording**

1. Design the `StepRecord` structure.
2. Decide how changed bytes are represented.
3. Capture before and after state.
4. Generate a diff.
5. Store the record.
6. Test that the recorded changes can be reversed and reapplied.

The next major milestone is reliable backward and forward execution through recorded history.