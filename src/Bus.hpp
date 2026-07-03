#pragma once
#include <cstdint>
#include <array>
#include <memory>

#include "CPU.hpp"
#include "PPU.hpp"
#include "APU.hpp"
#include "Cartridge.hpp"

class Bus {
public:
    Bus();
    ~Bus();

    CPU cpu;
    PPU ppu;
    APU apu;
    std::shared_ptr<Cartridge> cart;
    uint8_t cpuRam[2048];
    uint8_t controller[2];

    void SetSampleFrequency(uint32_t sample_rate);
    double dAudioSample = 0.0;

    void    cpuWrite(uint16_t addr, uint8_t data);
    uint8_t cpuRead(uint16_t addr, bool bReadOnly = false);

    void insertCartridge(const std::shared_ptr<Cartridge>& cartridge);
    void reset();
    bool clock();

private:
    double dAudioTime = 0.0;
    double dAudioGlobalTime = 0.0;
    double dAudioTimePerNESClock = 0.0;
    double dAudioTimePerSystemSample = 0.0f;

    uint32_t nSystemClockCounter = 0;
    uint8_t controller_state[2];

    uint8_t dma_page = 0x00;
    uint8_t dma_addr = 0x00;
    uint8_t dma_data = 0x00;

    bool dma_dummy = true;
    bool dma_transfer = false;
};
