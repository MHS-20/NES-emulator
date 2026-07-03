#include "Mapper_066.hpp"

Mapper_066::Mapper_066(uint8_t prgBanks, uint8_t chrBanks) : Mapper(prgBanks, chrBanks) {}
Mapper_066::~Mapper_066() {}

bool Mapper_066::cpuMapRead(uint16_t addr, uint32_t &mapped_addr, uint8_t &data) {
    if (addr >= 0x8000 && addr <= 0xFFFF) {
        mapped_addr = nPRGBankSelect * 0x8000 + (addr & 0x7FFF);
        return true;
    }
    return false;
}

bool Mapper_066::cpuMapWrite(uint16_t addr, uint32_t &mapped_addr, uint8_t data) {
    if (addr >= 0x8000 && addr <= 0xFFFF) {
        nPRGBankSelect = (data >> 4) & 0x07;
        nCHRBankSelect = data & 0x0F;
    }
    return false;
}

bool Mapper_066::ppuMapRead(uint16_t addr, uint32_t &mapped_addr) {
    if (addr < 0x2000) {
        mapped_addr = nCHRBankSelect * 0x2000 + addr;
        return true;
    }
    return false;
}

bool Mapper_066::ppuMapWrite(uint16_t addr, uint32_t &mapped_addr) {
    if (addr < 0x2000) {
        if (nCHRBanks == 0) {
            mapped_addr = addr;
            return true;
        }
    }
    return false;
}

void Mapper_066::reset() {
    nPRGBankSelect = 0;
    nCHRBankSelect = 0;
}
