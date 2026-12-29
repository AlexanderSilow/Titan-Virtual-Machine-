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
        case Registers::SP: return SP;
        case Registers::PC: return PC;
        default: throw std::runtime_error("Unknown register");
    }
}

void CPU::run(RAM &ram) {
    while (true) {
        if (ram.load(PC).instruction == 0) {
            PC++;
            continue;
        }

        if (ram.load(PC).instruction == Instructions::Move) {
            if (ram.load(PC).register_ == Registers::PC) { setRegisterValue(ram, ram.load(PC).value); continue; }
            setRegisterValue(ram, ram.load(PC).value);
        }
        else if (ram.load(PC).instruction == Instructions::MoveReg) {
            if (ram.load(PC).register_ == Registers::PC) { setRegisterValue(ram, getRegisterFromByte(ram.load(PC).value)); continue;}
            setRegisterValue(ram, getRegisterFromByte(ram.load(PC).value));
        }
        else if (ram.load(PC).instruction == Instructions::Add) {
            setRegisterValue(ram, getRegisterFromByte(ram.load(PC).register_) + ram.load(PC).value);
        }
        else if (ram.load(PC).instruction == Instructions::AddReg) {
            setRegisterValue(ram, getRegisterFromByte(ram.load(PC).register_) + getRegisterFromByte(ram.load(PC).value));
        }
        else if (ram.load(PC).instruction == Instructions::Sub) {
            setRegisterValue(ram, getRegisterFromByte(ram.load(PC).register_) - ram.load(PC).value);
        }
        else if (ram.load(PC).instruction == Instructions::SubReg) {
            setRegisterValue(ram, getRegisterFromByte(ram.load(PC).register_) - getRegisterFromByte(ram.load(PC).value));
        }
        else if (ram.load(PC).instruction == Instructions::Compare) {
            int difference = getRegisterFromByte(ram.load(PC).register_) - ram.load(PC).value;
            if (difference == 0)        { FL = 1; }
            else if (difference > 0)    { FL = 2; }
            else                        { FL = 4; }
        }
        else if (ram.load(PC).instruction == Instructions::CompareReg) {
            int difference = getRegisterFromByte(ram.load(PC).register_) - getRegisterFromByte(ram.load(PC).value);
            if (difference == 0)        { FL = 1; }
            else if (difference > 0)    { FL = 2; }
            else                        { FL = 4; }
        }
        else if (ram.load(PC).instruction == Instructions::And) {
            u16 register_ = getRegisterFromByte(ram.load(PC).register_);
            u16 value = ram.load(PC).value;

            setRegisterValue(ram, register_ & value);
        }
        else if (ram.load(PC).instruction == Instructions::AndReg) {
            u16 register_ = getRegisterFromByte(ram.load(PC).register_);
            u16 value     = getRegisterFromByte(ram.load(PC).value);

            setRegisterValue(ram, register_ & value);
        }
        else if (ram.load(PC).instruction == Instructions::Nor) {
            u16 register_ = getRegisterFromByte(ram.load(PC).register_);
            u16 value = ram.load(PC).value;

            setRegisterValue(ram, ~(register_ | value));
        }
        else if (ram.load(PC).instruction == Instructions::NorReg) {
            u16 register_ = getRegisterFromByte(ram.load(PC).register_);
            u16 value     = getRegisterFromByte(ram.load(PC).value);

            setRegisterValue(ram, ~(register_ | value));
        }
        else if (ram.load(PC).instruction == Instructions::Load) {
            setRegisterValue(ram, ram.load(MP).value);
        }
        else if (ram.load(PC).instruction == Instructions::Store) {
            if (ram.load(PC).register_ == 0) {
                ram.store(MP, {0, 0, ram.load(PC).value});
            } else {
                ram.store(MP, {0, 0, getRegisterFromByte(ram.load(PC).register_)});
            }
        }
        else if (ram.load(PC).instruction == Instructions::LoadMacro) {
            setRegisterValue(ram, ram.load(MM).value);
        }
        else if (ram.load(PC).instruction == Instructions::StoreMacro) {
            if (ram.load(PC).register_ == 0) {
                ram.store(MM, {0, 0, ram.load(PC).value});
            } else {
                ram.store(MM, {0, 0, getRegisterFromByte(ram.load(PC).register_)});
            }
        }
        else if (ram.load(PC).instruction == Instructions::Syscall) {
            switch (R) {
                case 0: return;
                case 1: std::cout << A;    break;
                case 2: std::cout << '\n'; break;
                default: throw std::runtime_error("Unknown syscall");
            }
        }

        PC++;
    }
}
