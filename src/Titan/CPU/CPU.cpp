#include "CPU.hpp"
#include "ByteCode/Instructions/Instructions.hpp"
#include "ByteCode/Registers/Registers.hpp"

#include <cmath>
#include <iostream>
#include <ostream>
#include <stdexcept>

#include "Rune/ASM/Token.hpp"

using namespace Titan;

void CPU::setRegisterValue(RAM& ram, u16 value) {
    switch (ram.load(PC).register_) {
        case Registers::A:  A  = value; break;
        case Registers::B:  B  = value; break;
        case Registers::C:  C  = value; break;
        case Registers::D:  D  = value; break;
        case Registers::E:  E  = value; break;
        case Registers::F:  F  = value; break;
        case Registers::R:  R  = value; break;
        case Registers::FL: FL = value; break;
        case Registers::MP: MP = value; break;
        case Registers::MM: MM = value; break;
        case Registers::MB: MB = value; break;
        case Registers::SP: SP = value; break;
        case Registers::PC: PC = value; break;
        default: throw std::runtime_error("Unknown register");
    }
}

u16 CPU::getRegisterFromByte(u8 register_) const {
    switch (register_) {
        case Registers::A:  return A;
        case Registers::B:  return B;
        case Registers::C:  return C;
        case Registers::D:  return D;
        case Registers::E:  return E;
        case Registers::F:  return F;
        case Registers::R:  return R;
        case Registers::FL: return FL;
        case Registers::MP: return MP;
        case Registers::MM: return MM;
        case Registers::MB: return MB;
        case Registers::SP: return SP;
        case Registers::PC: return PC;
        default: throw std::runtime_error("Unknown register");
    }
}

void CPU::run(std::vector<RAM> &banks) {
    RAM& ram = banks[0];

    while (true) {
        MemoryBox box = ram.load(PC);

        if (box.instruction == 0) {
            PC++;
            continue;
        }

        if (box.instruction == Instructions::Move) {
            if (box.register_ == Registers::PC) { setRegisterValue(ram, box.value); continue; }
            setRegisterValue(ram, box.value);
        }
        else if (box.instruction == Instructions::MoveReg) {
            if (box.register_ == Registers::PC) { setRegisterValue(ram, getRegisterFromByte(box.value)); continue;}
            setRegisterValue(ram, getRegisterFromByte(box.value));
        }
        else if (box.instruction == Instructions::Add) {
            setRegisterValue(ram, getRegisterFromByte(box.register_) + box.value);
        }
        else if (box.instruction == Instructions::AddReg) {
            setRegisterValue(ram, getRegisterFromByte(box.register_) + getRegisterFromByte(box.value));
        }
        else if (box.instruction == Instructions::Sub) {
            setRegisterValue(ram, getRegisterFromByte(box.register_) - box.value);
        }
        else if (box.instruction == Instructions::SubReg) {
            setRegisterValue(ram, getRegisterFromByte(box.register_) - getRegisterFromByte(box.value));
        }
        else if (box.instruction == Instructions::Compare) {
            int difference = getRegisterFromByte(box.register_) - box.value;
            if (difference == 0)        { FL = 1; }
            else if (difference > 0)    { FL = 2; }
            else                        { FL = 4; }
        }
        else if (box.instruction == Instructions::CompareReg) {
            int difference = getRegisterFromByte(box.register_) - getRegisterFromByte(box.value);
            if (difference == 0)        { FL = 1; }
            else if (difference > 0)    { FL = 2; }
            else                        { FL = 4; }
        }
        else if (box.instruction == Instructions::And) {
            u16 register_ = getRegisterFromByte(box.register_);
            u16 value = box.value;

            setRegisterValue(ram, register_ & value);
        }
        else if (box.instruction == Instructions::AndReg) {
            u16 register_ = getRegisterFromByte(box.register_);
            u16 value     = getRegisterFromByte(box.value);

            setRegisterValue(ram, register_ & value);
        }
        else if (box.instruction == Instructions::Nor) {
            u16 register_ = getRegisterFromByte(box.register_);
            u16 value = box.value;

            setRegisterValue(ram, ~(register_ | value));
        }
        else if (box.instruction == Instructions::NorReg) {
            u16 register_ = getRegisterFromByte(box.register_);
            u16 value     = getRegisterFromByte(box.value);

            setRegisterValue(ram, ~(register_ | value));
        }
        else if (box.instruction == Instructions::Load) {
            setRegisterValue(ram, banks[MB].load(MP).value);
        }
        else if (box.instruction == Instructions::Store) {
            if (box.register_ == 0) {
                banks[MB].store(MP, {0, 0, box.value});
            } else {
                banks[MB].store(MP, {0, 0, getRegisterFromByte(box.register_)});
            }
        }
        else if (box.instruction == Instructions::LoadMacro) {
            setRegisterValue(ram, ram.load(MM).value);
        }
        else if (box.instruction == Instructions::StoreMacro) {
            if (box.register_ == 0) {
                ram.store(MM, {0, 0, box.value});
            } else {
                ram.store(MM, {0, 0, getRegisterFromByte(box.register_)});
            }
        }
        else if (box.instruction == Instructions::Syscall) {
            switch (R) {
                case 0: return;
                case 1: std::cout << A;        break;
                case 2: std::cout << '\n';     break;
                case 3: window.open();         break;
                case 4: window.close();        break;
                case 5: window.draw(banks[1]); break;
                case 6: A = window.isDown(A);  break;
                default: throw std::runtime_error("Unknown syscall");
            }
        }

        PC++;
    }
}
