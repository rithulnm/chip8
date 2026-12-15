
#include "disassembler.hpp"
#include <sstream>
#include <iomanip>

std::string disassemble(std::uint16_t opcode, const Quirks& quirks) {
    std::ostringstream out;

    auto reg = [](std::uint8_t index) {
        return "0123456789ABCDEF"[index & 0x0F];
    };

    auto hexValue = [&](unsigned int value, int width) {
        out << "0x"
            << std::uppercase << std::hex
            << std::setw(width) << std::setfill('0')
            << value;
    };

    auto invalid = [&]() {
        out << "INVALID ";
        hexValue(opcode, 4);
    };

    std::uint8_t family = (opcode & 0xF000) >> 12;

    std::uint8_t X = (opcode & 0x0F00) >> 8;
    std::uint8_t Y = (opcode & 0x00F0) >> 4;
    std::uint8_t N = opcode & 0x000F;

    std::uint8_t NN = opcode & 0x00FF;
    std::uint16_t NNN = opcode & 0x0FFF;

    switch (family) {
        case 0x0: {
            if (opcode == 0x00E0) out << "CLS";
            else if (opcode == 0x00EE) out << "RET";
            else {
                out << "SYS ";
                hexValue(NNN, 3);
            }
            break;
        }

        case 0x1: {
            out << "JP ";
            hexValue(NNN, 3);
            break;
        }

        case 0x2: {
            out << "CALL ";
            hexValue(NNN, 3);
            break;
        }

        case 0x3: {
            out << "SE V" << reg(X) << ", ";
            hexValue(NN, 2);
            break;
        }

        case 0x4: {
            out << "SNE V" << reg(X) << ", ";
            hexValue(NN, 2);
            break;
        }

        case 0x5: {
            if (N != 0) invalid();
            else out << "SE V" << reg(X) << ", V" << reg(Y);
            break;
        }

        case 0x6: {
            out << "LD V" << reg(X) << ", ";
            hexValue(NN, 2);
            break;
        }

        case 0x7: {
            out << "ADD V" << reg(X) << ", ";
            hexValue(NN, 2);
            break;
        }

        case 0x8: {
            switch (N) {
                case 0: out << "LD V" << reg(X) << ", V" << reg(Y); break;
                case 1:
                    out << "OR V" << reg(X) << ", V" << reg(Y);
                    if (quirks.logicResetsVF) out << " [VF=0]";
                    break;
                case 2:
                    out << "AND V" << reg(X) << ", V" << reg(Y);
                    if (quirks.logicResetsVF) out << " [VF=0]";
                    break;
                case 3:
                    out << "XOR V" << reg(X) << ", V" << reg(Y);
                    if (quirks.logicResetsVF) out << " [VF=0]";
                    break;
                case 4: out << "ADD V" << reg(X) << ", V" << reg(Y); break;
                case 5: out << "SUB V" << reg(X) << ", V" << reg(Y); break;
                case 6:
                    out << "SHR V" << reg(X);
                    if (quirks.shiftUsesVY) out << ", V" << reg(Y);
                    break;
                case 7: out << "SUBN V" << reg(X) << ", V" << reg(Y); break;
                case 0xE:
                    out << "SHL V" << reg(X);
                    if (quirks.shiftUsesVY) out << ", V" << reg(Y);
                    break;
                default: invalid(); break;
            }
            break;
        }

        case 0x9: {
            if (N != 0) invalid();
            else out << "SNE V" << reg(X) << ", V" << reg(Y);
            break;
        }

        case 0xA: {
            out << "LD I, ";
            hexValue(NNN, 3);
            break;
        }

        case 0xB: {
            if (quirks.jumpUsesVX) out << "JP V" << reg(X) << ", ";
            else out << "JP V0, ";
            hexValue(NNN, 3);
            break;
        }

        case 0xC: {
            out << "RND V" << reg(X) << ", ";
            hexValue(NN, 2);
            break;
        }

        case 0xD: {
            out << "DRW V" << reg(X) << ", V" << reg(Y) << ", ";
            hexValue(N, 1);

            if (quirks.displayWait) out << " [WAIT]";
            if (quirks.clipSprites) out << " [clip]";
            else out << " [wrap]";
            break;
        }

        case 0xE: {
            if (NN == 0x9E) out << "SKP V" << reg(X);
            else if (NN == 0xA1) out << "SKNP V" << reg(X);
            else invalid();
            break;
        }

        case 0xF: {
            if (NN == 0x07) out << "LD V" << reg(X) << ", DT";
            else if (NN == 0x15) out << "LD DT, V" << reg(X);
            else if (NN == 0x18) out << "LD ST, V" << reg(X);
            else if (NN == 0x1E) out << "ADD I, V" << reg(X);
            else if (NN == 0x0A) out << "LD V" << reg(X) << ", K";
            else if (NN == 0x29) out << "LD F, V" << reg(X);
            else if (NN == 0x33) out << "LD B, V" << reg(X);
            else if (NN == 0x55 || NN == 0x65) {
                if (NN == 0x55) out << "LD [I], V" << reg(X);
                else out << "LD V" << reg(X) << ", [I]";

                if (quirks.loadStoreIncrementsI) {
                    out << " [I+=" << (int)X + 1 << "]";
                }
            }
            else invalid();
            break;
        }

        default: {
            invalid();
            break;
        }
    }

    return out.str();
}

ControlFlowInfo getControlFlow(std::uint16_t opcode, std::uint16_t address, const Quirks&){
    ControlFlowInfo info;

    std::uint8_t family = (opcode & 0xF000) >> 12;
    std::uint8_t N = opcode & 0x000F;
    std::uint8_t NN = opcode & 0x00FF;

    switch (family) {
        // JP NNN
        case 0x1:
            info.type = ControlFlowType::Jump;
            info.target = opcode & 0x0FFF;
            break;

        // CALL NNN
        case 0x2:
            info.type = ControlFlowType::Call;
            info.target = opcode & 0x0FFF;
            break;

        // SE VX, NN
        case 0x3:
        // SNE VX, NN
        case 0x4:
            info.type = ControlFlowType::ConditionalSkip;
            info.nextAddress = address + 2;
            info.skipAddress = address + 4;
            break;

        // SE VX, VY
        case 0x5:
            if (N == 0) {
                info.type = ControlFlowType::ConditionalSkip;
                info.nextAddress = address + 2;
                info.skipAddress = address + 4;
            }
            break;

        // SNE VX, VY
        case 0x9:
            if (N == 0) {
                info.type = ControlFlowType::ConditionalSkip;
                info.nextAddress = address + 2;
                info.skipAddress = address + 4;
            }
            break;

        // JP V0/VX, NNN
        case 0xB:
            info.type = ControlFlowType::DynamicJump;
            break;

        // SKP VX / SKNP VX
        case 0xE:
            if (NN == 0x9E || NN == 0xA1) {
                info.type = ControlFlowType::ConditionalSkip;
                info.nextAddress = address + 2;
                info.skipAddress = address + 4;
            }
            break;
    }

    return info;
}