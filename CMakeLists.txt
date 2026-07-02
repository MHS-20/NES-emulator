cmake_minimum_required(VERSION 3.16)
project(nes-emulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)

add_executable(nes-emulator
    src/main.cpp
    src/Bus.cpp
    src/CPU.cpp
    src/PPU.cpp
    src/APU.cpp
    src/Cartridge.cpp
    src/Mapper.cpp
    src/Mapper_000.cpp
    src/Mapper_001.cpp
    src/Mapper_002.cpp
    src/Mapper_003.cpp
    src/Mapper_004.cpp
    src/Mapper_066.cpp
)

target_include_directories(nes-emulator PRIVATE src ${SDL2_INCLUDE_DIRS})
target_link_libraries(nes-emulator ${SDL2_LIBRARIES})
