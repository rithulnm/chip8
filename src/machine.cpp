#include "machine.hpp"

void runFrame(CPU& cpu, std::uint32_t instructionBudget, std::vector<InputEvent>& inputQueue) {
    cpu.cyclesInFrame = 0;

    for (auto it = inputQueue.begin(); it != inputQueue.end();) {
        if (it->frame <= cpu.frameNumber) {
            if (it->key < cpu.keys.size()) {
                std::uint8_t key = it->key;

                if (it->pressed) {
                    cpu.keys[key] = true;
                    cpu.keyPressed[key] = true;
                }
                else {
                    cpu.keys[key] = false;
                }
            }

            it = inputQueue.erase(it);
        }
        else {
            ++it;
        }
    }

    if (cpu.waitingForKey) {
        handleKeyPress(cpu);
    }

    if (cpu.fault == CPUFault::None && !cpu.waitingForKey) {
        while (cpu.cyclesInFrame < instructionBudget) {
            if (!executeInstruction(cpu)) {
                break;
            }

            if (cpu.drawWaiting) {
                break;
            }

            cpu.cyclesInFrame++;

            if (cpu.waitingForKey) {
                break;
            }
        }
    }

    if (cpu.fault == CPUFault::None) {
        tickTimers(cpu);
        cpu.drawReady = true;
        cpu.frameNumber++;
    }
}

bool step(CPU& cpu) {
    if (cpu.fault == CPUFault::None && !cpu.waitingForKey && !cpu.drawWaiting){
        return executeInstruction(cpu);
    }
    return false;
}