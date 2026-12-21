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
- All 323 disassembler tests passed at this stage.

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
- All 25 breakpoint tests passed at this stage.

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

**Current status at this stage**
- The main debugger layout and its core inspection panels are integrated.
- Execution and history controls are connected to the existing runtime requests.
- Breakpoint controls are connected to the breakpoint backend.
- UI spacing, alignment and a few visual refinements are still being adjusted.
- The current UI changes have not yet been committed.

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

**Status at this stage**
- Disassembly inspection and history-navigation scrolling improvements are implemented.
- Splash screen and CPU fault screen visual refinements are complete.
- The updated splash screen and fault screen have been visually reviewed.
- The latest UI changes are ready for a final build/test pass and commit.

## 2026-12-16 to 2026-12-17: Breakpoint and runtime fixes

**Breakpoint resume behaviour**
- Investigated a bug where using the Continue button could immediately pause again at the same breakpoint.
- Corrected the pause-transition handling so resuming from a breakpoint activates the one-time skip mechanism.
- Kept the skip limited to the breakpoint being resumed from, allowing later visits to the same address to trigger normally.
- Rechecked the interaction between keyboard pause/resume and the ImGui Continue button.

**Input synchronisation**
- Investigated input-state inconsistencies around runtime changes and reset.
- Added input-sample synchronisation so the emulator's logical held-key state stays aligned with the physical keyboard state.
- Kept held-key state and new keypress events separate.
- Checked that the debugger's history and input handling continue to work together.

**Validation**
- Rebuilt and tested the affected runtime behaviour.
- Confirmed the breakpoint-resume and input-synchronisation fixes before continuing with debugger features.

## 2026-12-17 to 2026-12-19: Conditional breakpoints and memory-write breakpoints

**Conditional breakpoints**
- Extended the breakpoint backend beyond unconditional address breakpoints.
- Added `ConditionOperator` with six comparisons:
  - Equal.
  - NotEqual.
  - Less.
  - Greater.
  - LessEqual.
  - GreaterEqual.
- Added `BPCondition` to associate a condition with a breakpoint address.
- Added `setBreakpointCondition()` and `clearBreakpointCondition()`.
- Implemented condition evaluation through `breakpointMatches()`.
- Supported comparisons against V0–VF, I, PC, SP, the delay timer and the sound timer.
- Added a UI popup for configuring and editing breakpoint conditions.
- Added validation for the hexadecimal comparison value.
- Kept unconditional breakpoints available when no condition is configured.

**Memory-write breakpoints**
- Added a separate collection of memory addresses watched for writes.
- Added `addMemoryWriteBreakpoint()`, `removeMemoryWriteBreakpoint()` and `hasMemoryWriteBreakpoint()`.
- Added memory-write detection through `memoryWriteBreakpointMatches()`.
- Recorded the addresses written by an instruction in `StepRecord::memoryWrites`.
- Restored the recorded memory-write information when moving forward through history.
- Added memory-write breakpoint controls to the memory inspector.
- Displayed the address when a watched write causes execution to pause.
- Checked writes by address, not only whether the stored byte's value changed. A write of the same value still counts as a write.

**Testing**
- Expanded the breakpoint tests to cover conditional comparisons and memory-write breakpoints.
- Tested invalid memory-write breakpoint addresses.
- Tested memory writes where the resulting value is unchanged.
- Updated breakpoint test count: 45 tests passed.

## 2026-12-18 to 2026-12-20: Watch tab and interface organisation

**Watch tab**
- Added a Watch workspace tab.
- Added support for monitoring CPU registers and memory addresses.
- Added watch entries for general registers and special registers.
- Added memory-address watches.
- Added input validation when adding a watch.
- Added current and previous values to each watch entry.
- Added temporary change highlighting when a watched value changes.
- Added controls for adding and removing watches.

**UI state organisation**
- Grouped interface state into `UIState` and smaller related state structures.
- Added dedicated state for disassembly, instruction inspection, register tracking, watch entries and memory highlights.
- Added `resetUIState()` to initialise or reset interface state in one place.
- Kept UI-only inspection state separate from CPU execution state.
- Kept the selected memory address and selected disassembly address as UI state rather than modifying the machine.

**Workspace**
- Added the Watch tab to the existing workspace.
- The workspace now contains four tabs:
  - Watch.
  - Disassembly.
  - Registers.
  - Memory.
- Set Disassembly as the initially selected workspace tab.
- Continued refining the memory toolbar and selected-byte inspector.
- Improved visual distinction between active memory filters and inactive filters.
- Added clearer navigation to PC and I.
- Kept memory inspection separate from machine execution.

## 2026-12-20 to 2026-12-21: Final debugger interface integration

**Disassembly**
- Continued refining disassembly navigation and inspection.
- Added control-flow information to support inspecting jump, call, conditional-skip and dynamic-jump destinations.
- Kept inspection navigation separate from actual CPU execution.
- Preserved the Follow PC behaviour and event-driven scrolling.

**Register and memory feedback**
- Added or refined temporary highlights for changed register values.
- Added history-driven memory change highlighting.
- Kept highlights temporary so the interface remains readable during execution.
- Retained the memory inspector's address, hexadecimal, decimal, binary and character information.
- Kept memory-write breakpoint hit information visible in the memory inspector.

**Interface integration**
- Connected the Watch, Disassembly, Registers and Memory tabs to the shared UI state.
- Kept the CPU and machine backend independent from the ImGui interface.
- Continued using the history object as read-only UI data.
- Reviewed the interface against the current source and updated the documentation to reflect the implemented features.

**Testing**
- Disassembler test count updated to 338 passed.
- Breakpoint test count updated to 45 passed.
- The source includes separate test executables for CPU behaviour, breakpoints, disassembly, hashing/history and Xorshift.
- The dedicated history test ROM remains available for manual execution-history testing.

## Current implementation status

### Machine and history backend

- Deterministic RNG state is included in machine-state hashing and serialization.
- Machine-state hashing uses FNV-1a.
- Machine-state serialization and restoration are implemented.
- Serialized machine state is 6246 bytes.
- Diff-based execution history is implemented.
- History records store byte changes, input state before and after, whether an instruction executed, and memory-write addresses.
- Reverse stepping and forward history replay are implemented.
- New execution from an earlier history position discards the old future.
- History is bounded to 10,000 records.

### Disassembler and breakpoints

- CHIP-8 opcode disassembly is implemented.
- Control-flow information is available for supported instruction types.
- Unconditional address breakpoints are implemented.
- Conditional breakpoints support six comparison operators.
- Conditional comparisons can use V0–VF, I, PC, SP, delay timer and sound timer.
- Memory-write breakpoints are implemented.
- Breakpoint resume uses one-time skipping to avoid immediately stopping at the same address.
- Breakpoint and disassembler tests have been expanded.

### Graphical debugger

- Dear ImGui is integrated with SDL2.
- The interface includes a header, CHIP-8 display, current-instruction panel, register and stack panels, workspace and execution controls.
- The workspace has Watch, Disassembly, Registers and Memory tabs.
- Disassembly supports address selection, instruction inspection, Follow PC and breakpoint configuration.
- The Watch tab monitors registers and memory addresses.
- The Registers tab displays general registers, special registers, timers and stack information.
- The Memory tab supports All Memory, ROM and Interpreter views, navigation to PC and I, selected-byte inspection and memory-write breakpoints.
- Execution controls include Continue/Pause, Step Back, Step Forward, Reset and execution-speed adjustment.
- History position and memory/register changes are reflected in the interface.
- UI state is grouped separately from CPU execution state.

## Future work

The core debugger and graphical interface are implemented. The following remain possible future extensions rather than requirements for the current implementation:

- Full execution-session replay and replay-file saving/loading.
- A dedicated force-new-branch control.
- A formal replay-file format.
- Further layout and responsive-window improvements.
- Additional debugging features beyond the current CHIP-8 scope.

## Project completion status

**PELIT CHIP-8**
- Core emulator implementation complete.
- Compatibility behaviour, runtime controls, audio, graphics and fault handling implemented.
- Tested with the selected Timendus ROMs and real games.

**PELIT Debugger**
- Deterministic execution foundation implemented.
- Machine-state hashing, serialization and restoration implemented and tested.
- Diff-based execution history implemented.
- Reverse stepping and forward history replay implemented and tested.
- Bounded history implemented.
- Disassembler and control-flow inspection implemented.
- Unconditional, conditional and memory-write breakpoints implemented.
- Runtime stepping and breakpoint integration implemented.
- Dear ImGui debugger interface integrated.
- Watch, Disassembly, Registers and Memory tabs implemented.
- Current focus: final review, regression testing, documentation and release preparation.

## Rules learned

- Keep CPU execution independent from SDL and the UI.
- Make machine state explicit and serializable.
- Deterministic replay requires controlling every source of machine-state variation, including RNG and input.
- A history record must capture enough information to restore both machine state and input state.
- Reverse and forward stepping should restore recorded states, not re-execute instructions.
- Branching from an earlier point must discard the previous future.
- Keep UI inspection state separate from actual machine execution state.
- Test breakpoint behaviour at the runtime level as well as testing the backend functions.
- A write breakpoint must detect a write operation, not merely a changed byte value.
- Fix the underlying state transition rather than patching the visible symptom.
- Understand the implementation before refactoring or adding more features.

## References

- CHIP-8 technical overview: https://tobiasvl.github.io/blog/write-a-chip-8-emulator/
- Timendus CHIP-8 test suite: https://github.com/Timendus/chip8-test-suite
- Dear ImGui: https://github.com/ocornut/imgui
- Dear ImGui documentation: https://github.com/ocornut/imgui/wiki
- SDL2 wiki: https://wiki.libsdl.org/SDL2/FrontPage
- Debugger overview: https://tartanllama.xyz/posts/writing-a-linux-debugger/setup/