#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <memory>

#include "Mapper.hpp"
#include "Mapper_000.hpp"
#include "Mapper_001.hpp"
#include "Mapper_002.hpp"
#include "Mapper_003.hpp"
#include "Mapper_004.hpp"
#include "Mapper_066.hpp"

class Cartridge {
public:
    Cartridge(const std::string& sFileName);
    ~Cartridge();

    bool ImageValid();

    bool cpuRead(uint16_t addr, uint8_t &data);
    bool cpuWrite(uint16_t addr, uint8_t data);

    bool ppuRead(uint16_t addr, uint8_t &data);
    bool ppuWrite(uint16_t addr, uint8_t data);

    void reset();

    Mirror mirror();

    std::shared_ptr<Mapper> GetMapper();

private:
    bool bImageValid = false;
    Mirror hw_mirror = Mirror::HORIZONTAL;

    uint8_t nMapperID = 0;
    uint8_t nPRGBanks = 0;
    uint8_t nCHRBanks = 0;

    std::vector<uint8_t> vPRGMemory;
    std::vector<uint8_t> vCHRMemory;

    std::shared_ptr<Mapper> pMapper;
};
