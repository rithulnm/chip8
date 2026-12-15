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
- Use a `boundary()` operation to handle frame-level changes separately from instruction execution.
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

## 2026-12-10 to 2026-12-11: Input handling and execution boundaries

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
- Implemented `hashState()` to calculate a 64-bit hash of the machine's execution state using FNV-1a.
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
- All initial hash and state tests passed.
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

## 2026-12-12: Diff-based execution history

**Done**
- Introduced `byteChange` to represent a changed byte using its index and its values before and after execution.
- Introduced `StepRecord` to store the changes produced by one execution step.
- Added `instructionExecuted` to distinguish instruction execution from boundary-only state changes.
- Stored `inputBefore` and `inputAfter` in every history record so input state can also be restored.
- Implemented `compareStates()` to compare serialized machine states and produce a list of changed bytes.
- Introduced the `History` structure, containing execution records and a cursor.
- Implemented `recordStep()` to save the state before and after execution, compare them, and append the resulting record.
- Implemented `stepBack()` to reverse recorded byte changes and restore the previous input state.
- Implemented `stepForward()` to reapply recorded changes and restore the subsequent input state.

**Design decisions**
- Store only changed bytes instead of a complete machine snapshot in every history record.
- Keep both the previous and next values in each `byteChange`, allowing the same record to support reverse and forward execution.
- Use the history cursor to represent the current position in execution history.
- Treat `cursor == records.size()` as the live history head.
- When moving backward, preserve future records so they can be replayed.
- When recording new execution from an earlier history position, discard the old future before appending the new record.
- Keep the history implementation separate from the CPU.

**Testing**
- Tested state restoration while moving backward and forward through history.
- Tested history branching and discarding future records.
- Tested input-state restoration.
- Tested bounded history and oldest-record eviction.
- Tested replay and new execution after history eviction.
- All 18 hash and history tests passed.

**Milestone result**
- Diff-based execution history is implemented.
- The machine can move backward through recorded execution and replay previously recorded states without re-executing the CPU instructions.

## 2026-12-12: Disassembler implementation

**Done**
- Added `disassembler.hpp` and `disassembler.cpp`.
- Implemented `disassemble()` to convert CHIP-8 opcodes into readable instruction strings.
- Added uppercase hexadecimal formatting and zero-padded opcode values.
- Added register formatting from `V0` through `VF`.
- Added invalid-opcode formatting.
- Included compatibility-quirk annotations where instruction behaviour depends on the selected preset.

**Examples of annotations**
- Display drawing behaviour: `[WAIT]`, `[wrap]` or `[clip]`.
- Logic instructions: `[VF=0]`.
- Jump behaviour: `JP V0` or `JP VX`.
- Load/store behaviour: `[I+=N]`.

**Testing**
- All 323 disassembler tests passed.

**Milestone result**
- Opcode disassembly is implemented and tested.
- The disassembler is ready to be used by the debugger interface.

## 2026-12-13: Runtime integration and manual stepping

**Done**
- Integrated the history system into `main.cpp`.
- Replaced direct frame execution in the runtime loop with repeated calls to `recordStep()`.
- Added keyboard controls for manual backward and forward stepping.
- Added `stepBackRequested` and `stepForwardRequested` flags to communicate input events from the platform layer to the main loop.
- Made manual stepping pause normal execution.
- Added a history cursor and record count to the debug output.
- Added state hashes to the debug output to verify state restoration and replay.
- Ensured forward stepping replays existing history when the cursor is behind the live head.
- Ensured forward stepping records a new execution step when the cursor is at the live head.
- Reset the frame accumulator after manual history navigation to avoid unwanted execution immediately after stepping.

**Current controls**

| Key | Action |
|---|---|
| `P` | Pause / Resume |
| `[` | Step backward |
| `]` | Step forward |
| `Backspace` | Reset the emulator |
| `-` / `=` | Decrease / Increase execution speed |

**Important behaviour**
- Manual stepping does not automatically resume execution.
- Moving backward changes the history cursor but preserves the recorded future.
- Moving forward through existing history restores saved state changes instead of executing the instruction again.
- At the live history head, forward stepping records a new execution step.
- New recording from an earlier cursor position discards the old future.
- History is bounded to 10,000 records. When the limit is exceeded, the oldest record is removed and the cursor is adjusted.

## 2026-12-13: Deterministic history test ROM

**Goal**
- Test execution history with a simple and predictable CHIP-8 program.
- Avoid the complexity of a full game, where user input, random behaviour and gameplay events make debugging results harder to interpret.

**Done**
- Created `roms/history_test.ch8`, a dedicated 36-byte test ROM.
- Designed it to repeatedly update registers, write values to memory, execute conditional skips and jump through a loop.
- Avoided input waits, random instructions, sound, drawing and timer-dependent gameplay.
- Used it to test reverse stepping and forward replay during actual emulator execution.

**Testing**
- Ran the ROM using the `chip48` preset and a fixed RNG seed.
- Executed the ROM and generated a history of recorded machine states.
- Stepped backward through multiple records and recorded the resulting state hashes.
- Stepped forward through the same records and verified that the hashes matched the corresponding backward-step hashes exactly.
- Continued execution from the live history head and verified that new records were created.
- Rewound again and replayed existing future records without changing the recorded history.
- Unpaused the emulator and verified that normal execution continued from the current state.

**Observed result**
- Reverse stepping restored the expected previous machine states.
- Forward replay reproduced the exact previously recorded states.
- State hashes matched across backward and forward navigation.
- The history cursor moved correctly.

## 2026-12-13: Breakpoint implementation

**Done**
- Added the `Breakpoints` structure to store breakpoint addresses.
- Implemented `addBreakpoint()`, `removeBreakpoint()` and `hasBreakpoint()`.
- Prevented duplicate breakpoint addresses.
- Integrated breakpoint checks into the runtime loop so execution pauses before executing an instruction at a breakpoint.
- Added one-time breakpoint skipping when resuming, allowing execution to proceed past the breakpoint instead of immediately stopping again.
- Verified that stepping backward and forward through history does not itself trigger breakpoint checks.

**Testing**
- Tested breakpoint insertion, duplicate prevention, removal and lookup.
- Tested runtime behaviour using `roms/history_test.ch8`.
- Confirmed that execution pauses at the configured address and can continue past it.
- All 25 breakpoint tests passed.

## 2026-12-13 to 2026-12-14: Dear ImGui debugger interface

**Goal**
- Replace the emulator's basic runtime presentation with an integrated debugger interface.
- Keep the CPU, machine and history implementation independent of the UI.
- Make execution state and debugging information visible while the emulator runs.

**Done**
- Added Dear ImGui as a Git submodule under `external/imgui`.
- Integrated the SDL2 platform backend and SDL_Renderer2 renderer backend.
- Added ImGui initialization, frame creation, rendering and shutdown to the platform layer.
- Forwarded SDL events to ImGui while preserving the emulator's existing keyboard controls.
- Built the main debugger layout with a header, CHIP-8 display, live state panels, workspace and execution controls.
- Kept the CHIP-8 display at its existing 640x320 rendering size.
- Added a live current-instruction panel showing the current PC, opcode and disassembly.
- Added live register, timer and stack information.
- Added workspace tabs for Disassembly, Registers and Memory.
- Added a disassembly table with address, opcode and instruction columns.
- Added a breakpoint gutter to the disassembly listing, allowing breakpoints to be toggled from the UI.
- Highlighted the current execution address in the disassembly listing.
- Added register inspection for general registers, special registers, timers and stack entries.
- Added memory inspection with All Memory, ROM and Interpreter views, plus navigation to the PC and I register.
- Added a selected-memory-byte inspector with hexadecimal, decimal, binary and character representations.
- Added Continue/Pause, Step Back, Step Forward and Reset controls.
- Added an execution-speed control and a history position indicator showing the current cursor and total recorded records.
- Passed the history object into the UI as a const reference for displaying history information without allowing the UI to mutate it.
- Added the selected disassembly address as UI state separate from the CPU's execution PC, so browsing an address does not change machine execution state.

**Current status**
- The main debugger layout and its core inspection panels are integrated.
- Execution and history controls are connected to the existing runtime requests.
- Breakpoint controls are connected to the breakpoint backend.
- UI spacing, alignment and a few visual refinements are still being adjusted.
- The current UI changes have not yet been committed.

**Next**
- Finish the remaining layout and visual adjustments.
- Build and test the updated interface, then commit the UI milestone.
- Continue with disassembly navigation while keeping the selected address independent of the execution PC.

## 2026-12-15: Debugger navigation and screen polish

**Disassembly inspection**
- Separated the actual execution PC (`cpu.pc`) from the selected disassembly address (`selectedAddress`) and the instruction being inspected (`inspectedPC`).
- Added an inspection-follow mode so the Current Instruction panel follows the live execution PC by default.
- Added a Follow PC control to return to live inspection after navigating elsewhere.
- Added double-click inspection of disassembly addresses without changing the emulator's execution state.
- Kept single-click row selection independent from instruction inspection.
- Updated the inspected opcode from memory so the panel reflects the selected inspection address.

**History navigation**
- Added automatic disassembly scrolling when stepping forward or backward changes the execution PC.
- Kept scrolling event-driven rather than continuously forcing the view to the current PC.
- Preserved independent inspection and selection while navigating execution history.

**Splash screen**
- Refined the splash screen's text hierarchy and positioning.
- Adjusted the PELIT title, subtitle and description sizes and spacing.
- Reworked the animated pixel equaliser, increasing its bar count, block size and maximum height.
- Kept the equaliser animation consistent with the existing purple accent colour and pixel-art styling.
- Tested and rejected a title glitch effect in favour of the cleaner static title.

**CPU fault screen**
- Reworked the fault screen to match the splash screen's visual style.
- Adjusted panel dimensions and positioning.
- Added matching top and bottom purple accent lines.
- Refined the title, fault-message and reset-instruction spacing and hierarchy.

**Rendering and scaling**
- Set the SDL renderer's logical size while drawing the splash and fault screens.
- Restored the renderer's default logical size before returning to the ImGui rendering path.
- Fixed the splash screen's missing `SDL_RenderPresent()` call.
- Preserved the existing debugger display scaling.

**Current status**
- Disassembly inspection and history-navigation scrolling improvements are implemented.
- Splash screen and CPU fault screen visual refinements are complete.
- The updated splash screen and fault screen have been visually reviewed.
- The latest UI changes are ready for a final build/test pass and commit.
