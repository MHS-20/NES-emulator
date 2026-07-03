#include "Mapper_004.hpp"
#include <cstring>

Mapper_004::Mapper_004(uint8_t prgBanks, uint8_t chrBanks) : Mapper(prgBanks, chrBanks) {
    vRAMStatic.resize(32 * 1024);
    std::memset(pRegister, 0, sizeof(pRegister));
    std::memset(pCHRBank, 0, sizeof(pCHRBank));
    std::memset(pPRGBank, 0, sizeof(pPRGBank));
}

Mapper_004::~Mapper_004() {}

bool Mapper_004::cpuMapRead(uint16_t addr, uint32_t &mapped_addr, uint8_t &data) {
    if (addr >= 0x6000 && addr <= 0x7FFF) {
        mapped_addr = 0xFFFFFFFF;
        data = vRAMStatic[addr & 0x1FFF];
        return true;
    }

    if (addr >= 0x8000 && addr <= 0x9FFF) {
        mapped_addr = pPRGBank[0] * 0x2000 + (addr & 0x1FFF);
        return true;
    }

    if (addr >= 0xA000 && addr <= 0xBFFF) {
        mapped_addr = pPRGBank[1] * 0x2000 + (addr & 0x1FFF);
        return true;
    }

    if (addr >= 0xC000 && addr <= 0xDFFF) {
        mapped_addr = pPRGBank[2] * 0x2000 + (addr & 0x1FFF);
        return true;
    }

    if (addr >= 0xE000 && addr <= 0xFFFF) {
        mapped_addr = pPRGBank[3] * 0x2000 + (addr & 0x1FFF);
        return true;
    }

    return false;
}

bool Mapper_004::cpuMapWrite(uint16_t addr, uint32_t &mapped_addr, uint8_t data) {
    if (addr >= 0x6000 && addr <= 0x7FFF) {
        mapped_addr = 0xFFFFFFFF;
        vRAMStatic[addr & 0x1FFF] = data;
        return true;
    }

    if (addr >= 0x8000 && addr <= 0x9FFF) {
        if (addr % 2 == 0) {
            nTargetRegister = data & 0x07;
            bPRGBankMode = (data & 0x40);
            bCHRInversion = (data & 0x80);
        } else {
            pRegister[nTargetRegister] = data;

            if (bCHRInversion) {
                pCHRBank[0] = pRegister[2];
                pCHRBank[1] = pRegister[3];
                pCHRBank[2] = pRegister[4];
                pCHRBank[3] = pRegister[5];
                pCHRBank[4] = pRegister[0] & 0xFE;
                pCHRBank[5] = (pRegister[0] & 0xFE) + 1;
                pCHRBank[6] = pRegister[1] & 0xFE;
                pCHRBank[7] = (pRegister[1] & 0xFE) + 1;
            } else {
                pCHRBank[0] = pRegister[0] & 0xFE;
                pCHRBank[1] = (pRegister[0] & 0xFE) + 1;
                pCHRBank[2] = pRegister[1] & 0xFE;
                pCHRBank[3] = (pRegister[1] & 0xFE) + 1;
                pCHRBank[4] = pRegister[2];
                pCHRBank[5] = pRegister[3];
                pCHRBank[6] = pRegister[4];
                pCHRBank[7] = pRegister[5];
            }

            if (bPRGBankMode) {
                pPRGBank[2] = pRegister[6] & 0x3F;
                pPRGBank[0] = nPRGBanks * 2 - 2;
            } else {
                pPRGBank[0] = pRegister[6] & 0x3F;
                pPRGBank[2] = nPRGBanks * 2 - 2;
            }
            pPRGBank[1] = pRegister[7] & 0x3F;
            pPRGBank[3] = nPRGBanks * 2 - 1;
        }

        return false;
    }

    if (addr >= 0xA000 && addr <= 0xBFFF) {
        if (addr % 2 == 0)
            mirrormode = (data & 0x01) ? Mirror::HORIZONTAL : Mirror::VERTICAL;
        else {
            // PRG RAM protect
        }
        return false;
    }

    if (addr >= 0xC000 && addr <= 0xDFFF) {
        if (addr % 2 == 0)
            nIRQReload = data;
        else
            nIRQCounter = 0x0000;
        return false;
    }

    if (addr >= 0xE000 && addr <= 0xFFFF) {
        if (addr % 2 == 0)
            bIRQEnable = false;
        else
            bIRQEnable = true;
        return false;
    }

    return false;
}

bool Mapper_004::ppuMapRead(uint16_t addr, uint32_t &mapped_addr) {
    if (addr < 0x2000) {
        uint8_t bank = addr / 0x0400;
        mapped_addr = pCHRBank[bank] * 0x0400 + (addr & 0x03FF);
        return true;
    }
    return false;
}

bool Mapper_004::ppuMapWrite(uint16_t addr, uint32_t &mapped_addr) {
    return false;
}

void Mapper_004::reset() {
    nTargetRegister = 0x00;
    bPRGBankMode = false;
    bCHRInversion = false;
    mirrormode = Mirror::HORIZONTAL;
    bIRQActive = false;
    bIRQEnable = false;
    bIRQUpdate = false;
    nIRQCounter = 0x0000;
    nIRQReload = 0x0000;

    std::memset(pRegister, 0, sizeof(pRegister));
    std::memset(pCHRBank, 0, sizeof(pCHRBank));

    pPRGBank[0] = 0;
    pPRGBank[1] = 1;
    pPRGBank[2] = nPRGBanks * 2 - 2;
    pPRGBank[3] = nPRGBanks * 2 - 1;
}

bool Mapper_004::irqState() {
    return bIRQActive;
}

void Mapper_004::irqClear() {
    bIRQActive = false;
}

void Mapper_004::scanline() {
    if (nIRQCounter == 0) {
        nIRQCounter = nIRQReload;
    } else {
        nIRQCounter--;
    }

    if (nIRQCounter == 0 && bIRQEnable) {
        bIRQActive = true;
    }
}

Mirror Mapper_004::mirror() {
    return mirrormode;
}
