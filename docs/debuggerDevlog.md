# PELIT Debugger Devlog

## 2026-12-08: Beginning the debugger project

**Goal**
- Extend the completed PELIT CHIP-8 emulator with a proper debugger.
- Build something technically meaningful rather than just adding a debugging UI.
- Prioritise deterministic execution, execution history, reverse stepping and state restoration.

**Research and decisions**
- Studied how debuggers represent execution history and restore previous machine states.
- Decided to build the debugger on top of the existing emulator rather than rewrite the CPU.
- Chose deterministic execution as a central requirement: replaying the same machine state and inputs should reproduce the same execution.
- Decided to keep the implementation understandable and scope-controlled.

## 2026-12-09: Debugger architecture and planning

**Decisions**
- Use a single RNG state so random instructions can be reproduced deterministically.
- Record input and timing changes as part of execution history.
- Use a `Boundary` operation to handle frame-level changes separately from instruction execution.
- Start with diff-based state recording rather than storing a complete machine snapshot after every instruction.
- Introduce snapshots only if history navigation becomes too slow.
- Keep the existing CPU implementation largely untouched.

**Planned capabilities**
- Pause and resume execution.
- Single-step execution.
- Breakpoints and disassembly.
- Step backward and forward.
- Bounded execution history.
- Machine-state restoration and deterministic replay.
- An SDL-based debugging interface.
- Replay files for saving and reproducing execution sessions.

## 2026-12-10 to 12: Input handling and execution boundaries

**Done**
- Introduced the `inputSample` structure to represent input using held-key and pressed-key bitmasks.
- Separated held-key state from new keypress events.
- Introduced `boundary()` to process frame-level changes.
- Implemented `step()` to execute one instruction or process a boundary.
- Implemented `runFrame()` using repeated calls to `step()`.
- Integrated timer updates, drawing readiness and keypad updates into boundary processing.
- Ensured pressed-key events are consumed after being processed.
- Handled blocked CPU states, including CPU faults, FX0A key waits and display waits.

**Decisions**
- Keep instruction execution and frame-boundary processing as separate operations.
- Preserve input events so they can eventually be recorded and replayed.
- Make execution progress explicit instead of hiding it inside a large frame loop.

## 2026-12-12: Machine-state hashing and serialization

**Done**
- Implemented `hashState()` to calculate a 64-bit hash of the machine's execution state.
- Added helpers for hashing 8-bit, 16-bit and 32-bit values.
- Implemented `saveState()` to serialize the machine state into a byte vector (`mState`).
- Implemented `loadState()` to restore machine state from a serialized byte vector.
- Added little-endian serialization and deserialization helpers.
- Added a state-size check to reject invalid serialized states.
- Confirmed the serialized state size is 6246 bytes.
- Added tests for identical states, register changes, multi-byte values, RNG changes, save/load restoration and invalid state sizes.

**State included**
- V registers and stack.
- Index register, program counter and stack pointer.
- Delay and sound timers.
- Held-key and pressed-key state.
- FX0A key-wait state.
- Display-wait state.
- CPU fault state.
- Cycles within the current frame.
- RNG state.
- Display memory.
- Main memory.

**Testing**
- All seven hash and state tests passed.
- The save/load round-trip test modified several machine fields, restored the saved state and verified that the resulting hash matched the original.
- Invalid state sizes were correctly rejected.

**Decisions**
- Use `std::vector<std::uint8_t>` for serialized machine state.
- Serialize only execution state, not configuration such as compatibility quirks.
- Keep serialization helpers private to `machine.cpp` using an anonymous namespace.
- Use state hashing as a verification mechanism for restoration.

**Milestone result**
- Machine-state hashing, serialization and restoration are implemented and tested.
- The foundation for recording and reversing execution is now in place.

## Current debugger status

**Completed**
- Input sampling and boundary processing.
- Instruction-level stepping.
- Machine-state hashing.
- Machine-state serialization and restoration.
- Initial automated tests for hashing and save/load.

**Next**
- Implement diff-based `StepRecord` objects.
- Capture machine state before and after an instruction.
- Compare the two states and store only changed bytes.
- Use recorded changes to implement backward and forward execution.
- Introduce bounded history.
- Continue toward deterministic replay and the debugging interface.

---

## Project status

**PELIT CHIP-8 v1.0**
- Complete.
- Core emulator, compatibility behaviour, runtime controls, audio, graphics, fault handling and game testing are finished.

**PELIT Debugger**
- In active development.
- State serialization and restoration foundation completed.
- Execution-history recording is the next major implementation stage.
