# NES Emulator

A Nintendo Entertainment System (NES / Famicom) emulator written in C++17, using SDL2 for video, audio, and input. It emulates the MOS 6502 CPU, the Ricoh 2C02 Picture Processing Unit (PPU), the 2A03 Audio Processing Unit (APU), and six cartridge memory mappers.

## Features

- **Accurate CPU emulation** — All 56 official 6502 opcodes, 13 addressing modes, and full interrupt handling (NMI, IRQ, reset).
- **Cycle-accurate PPU** — Per-cycle background/sprite fetch pipeline, scroll register system (Loopy's T/V registers), 8×8 and 8×16 sprite support, sprite zero hit detection, sprite overflow flag, and four nametable mirroring modes.
- **APU with 3 channels** — Two pulse wave channels with volume envelopes, sweep, and length counters; noise channel with an LFSR-based pseudo-random sequencer.
- **6 cartridge mappers** — NROM (0), MMC1 (1), UxROM (2), CNROM (3), MMC3 (4), and GxROM (66).
- **iNES 1.0 and NES 2.0** ROM format support.
- **Controller input** via keyboard.

## Controls

| NES Button | Keyboard |
|------------|----------|
| A          | X        |
| B          | Z        |
| Select     | A        |
| Start      | S        |
| D-Pad Up   | Up Arrow |
| D-Pad Down | Down Arrow |
| D-Pad Left | Left Arrow |
| D-Pad Right| Right Arrow |

- **R** key resets the emulator.
- **Escape** quits.

## Building

### Dependencies

- **CMake** ≥ 3.16
- **SDL2** (development libraries)
- A C++17 compiler (GCC or Clang)

### Build Instructions

```bash
mkdir build && cd build
cmake ..
make
```

### Running

```bash
./build/nes-emulator path/to/rom.nes
```

## Architecture

The emulator follows a hardware-accurate component model. Each NES chip is emulated as a separate C++ class, connected through a shared system bus:

```
  main.cpp  (SDL2 window, audio, input loop)
      │
   Bus     (address decoding, master clock, DMA, interrupt routing)
  ┌──┼──┐
 CPU  PPU  APU
       │
   Cartridge  (iNES parser, PRG/CHR ROM storage)
       │
   Mapper     (memory bank switching per game board)
```

### Clocking

The system runs on the NTSC NES master clock of ~5.37 MHz. On each master clock tick:

- The **PPU** advances one cycle (341 per scanline, 262 scanlines per frame).
- The **CPU** advances one cycle every third master tick (effective ~1.79 MHz).
- The **APU** ticks every master clock, but accumulates time toward the output sampling rate (44.1 kHz).

One complete frame is ~89,342 PPU cycles, yielding approximately 29,781 CPU cycles per frame.

---

## CPU

The CPU is a full emulation of the MOS 6502 used in the NES, running at ~1.79 MHz.

### Registers

| Register     | Size   | Purpose                        |
|-------------|--------|--------------------------------|
| Accumulator (A) | 8-bit | Arithmetic and logic results |
| X Index (X)     | 8-bit | Indexing and general use     |
| Y Index (Y)     | 8-bit | Indexing and general use     |
| Stack Pointer   | 8-bit | Points into page $01         |
| Program Counter | 16-bit| Next instruction address     |
| Status (P)      | 8-bit | Flags: C Z I D B U V N       |

### Status Flags

| Bit | Flag | Name              |
|-----|------|-------------------|
| 0   | C    | Carry             |
| 1   | Z    | Zero              |
| 2   | I    | Interrupt Disable |
| 3   | D    | Decimal (unused)  |
| 4   | B    | Break             |
| 5   | U    | Unused (always 1) |
| 6   | V    | Overflow          |
| 7   | N    | Negative          |

### Addressing Modes

The CPU supports 13 addressing modes:

- **Implied** — No operand (e.g., `CLC`, `INX`)
- **Immediate** — Operand is the next byte (`LDA #$10`)
- **Zero Page** — 8-bit address in zero page (`LDA $10`)
- **Zero Page,X / Zero Page,Y** — Indexed zero page (`LDA $10,X`)
- **Relative** — Signed 8-bit offset for branch instructions
- **Absolute** — Full 16-bit address (`LDA $1234`)
- **Absolute,X / Absolute,Y** — Indexed absolute, incurs +1 cycle on page crossing
- **Indirect** — `JMP ($1234)`, with the 6502 page-wrap bug on $xxFF
- **Indirect,X** — Pre-indexed indirect (`LDA ($10,X)`)
- **Indirect,Y** — Post-indexed indirect (`LDA ($10),Y`), incurs +1 cycle on page crossing

### Instruction Execution

Each `clock()` call, if the current instruction's cycle counter reaches zero, the CPU fetches the next opcode from the program counter, looks up the instruction in a 256-entry opcode table, resolves the effective address via the addressing mode, then executes the operation. Additional cycles are added when both the addressing mode and the operation signal a page-crossing penalty.

### Interrupts

- **NMI** (Non-Maskable Interrupt): Triggered by PPU VBlank. Saves PC and status to stack, loads vector from $FFFA-$FFFB. Always serviced.
- **IRQ** (Maskable Interrupt): Triggered by cartridge mappers (e.g., MMC3 scanline counter). Only serviced if the I flag is clear. Vector at $FFFE-$FFFF.
- **Reset**: Loads vector from $FFFC-$FFFD, initializes registers (SP=$FD, P=$24).

---

## PPU (Picture Processing Unit)

The PPU is a cycle-accurate emulation of the Ricoh 2C02.

### Internal Memory

| Buffer             | Size       | Description                        |
|-------------------|------------|------------------------------------|
| Nametables         | 2 × 1024 B | Background tile maps               |
| Pattern tables     | 2 × 4096 B | 8×8 tile graphics (planes)         |
| Palette RAM        | 32 B       | Color palette, mirrored at $3Fxx   |
| OAM (sprite RAM)   | 256 B      | Object Attribute Memory (sprites)  |
| Framebuffer        | 256 × 240  | Final pixel output (ARGB8888)      |

### Registers (CPU-accessible)

| Register   | Address | Access | Purpose                                  |
|-----------|---------|--------|------------------------------------------|
| PPUCTRL   | $2000   | Write  | NMI enable, nametable select, VRAM inc   |
| PPUMASK   | $2001   | Write  | Rendering enable/mask (bg, sprites)      |
| PPUSTATUS | $2002   | Read   | VBlank, sprite 0 hit, sprite overflow    |
| OAMADDR   | $2003   | Write  | OAM address pointer                      |
| OAMDATA   | $2004   | R/W    | OAM data port                            |
| PPUSCROLL | $2005   | Write×2| Fine/coarse scroll X then Y              |
| PPUADDR   | $2006   | Write×2| VRAM address (high byte then low byte)   |
| PPUDATA   | $2007   | R/W    | VRAM data port (auto-increment by 1 or 32) |

### Internal VRAM Addressing (Loopy's T and V)

The PPU maintains two internal 15-bit registers for the current render address:

- **V (vram_addr)**: Current VRAM address, updated during rendering.
- **T (tram_addr)**: Temporary address, latched from CPU writes and used when reloading X at cycle 257 or transferring Y during the pre-render scanline.

Bit layout: `{fine_y[3], nametable[2], coarse_y[5], coarse_x[5]}`

### Rendering Pipeline

Each PPU clock cycle on visible scanlines, the PPU runs a fetch pipeline organized into 8-cycle tile fetches:

1. **Cycle 0**: Load shift registers from previous tile data; fetch nametable byte (tile index).
2. **Cycle 2**: Fetch attribute table byte (palette for the tile block).
3. **Cycle 4**: Fetch pattern table low bitplane.
4. **Cycle 6**: Fetch pattern table high bitplane.
5. **Cycle 7**: Increment coarse X scroll.

Between tiles, the background and sprite pattern shift registers are shifted every cycle. At cycle 256, fine Y is incremented; at cycle 257, the coarse X component of T is transferred to V. On scanline -1 (pre-render), the full vertical component of T is repeatedly transferred to V at cycles 280–304.

### Sprite Rendering

At cycle 257 of each visible scanline, up to 8 sprites are evaluated for display on the next scanline. The PPU supports both 8×8 and 8×16 sprite sizes (selected via PPUCTRL bit 5). Sprite flipping (horizontal and vertical) is supported via byte-level bit-reversal on pattern bitplanes before loading into shift registers.

### Sprite Zero Hit

A sprite zero hit is flagged when a non-zero pixel from sprite #0 overlaps a non-zero background pixel, provided both rendering is enabled and the pixel is outside the left clipping region. This is critical for games that use it for split-screen scrolling (e.g., Super Mario Bros.).

### Nametable Mirroring

The PPU supports four mirroring modes for the $2000–$2FFF region:

- **Vertical**: Nametables A, B, A, B
- **Horizontal**: A, A, B, B
- **One-screen low**: All accesses to nametable 0
- **One-screen high**: All accesses to nametable 1

The cartridge and mapper determine the active mirroring mode.

### OAM DMA

When the CPU writes to $4014, the bus performs a 256-byte DMA transfer from CPU memory (at the page specified by the written value) into PPU OAM. This takes 513–514 CPU cycles and stalls the CPU for the duration.

### Color Palette

The emulator uses a hardcoded 64-entry NES palette in ARGB8888 format, matching the canonical NTSC palette. The PPU maps each pixel through palette RAM ($3F00–$3F1F) and the universal background color to produce a final output pixel.

---

## APU (Audio Processing Unit)

The APU emulates the audio hardware of the 2A03.

### Channels

| Channel   | Type          | Implementation                                        |
|-----------|---------------|-------------------------------------------------------|
| Pulse 1   | Square wave   | Additive sine synthesis (20 harmonics), duty cycle control, volume envelope, frequency sweep |
| Pulse 2   | Square wave   | Same as Pulse 1 (no sweep)                            |
| Noise     | Pseudo-random | LFSR-based shift-register sequencer, volume envelope, 16 preset periods |

The triangle wave and DMC (delta modulation) channels are not currently implemented.

### Internal Components

#### Duty Cycle Sequencer

Each pulse channel uses a 32-bit shift register to generate four duty cycle waveforms:

- **12.5%**: one high bit every 8 cycles
- **25%**: two consecutive high bits every 8 cycles
- **50%**: four consecutive high bits
- **75%**: inverted 25% waveform

#### Volume Envelope

Each channel has a volume envelope unit that can operate in two modes:

- **Constant volume**: Uses a 4-bit value written by the CPU directly as amplitude.
- **Decaying envelope**: Starts at maximum volume and decays to zero at a rate specified by a 4-bit period, with an optional loop/halt flag that freezes the envelope on completion.

The envelope restarts whenever the CPU writes to the channel's length/volume register.

#### Length Counter

Each channel has a 5-bit length counter that ticks at the half-frame rate (roughly 120 Hz). When it reaches zero, the channel is silenced. The halt flag (from the envelope unit) pauses the countdown.

#### Frequency Sweep (Pulse 1)

Pulse 1 has a frequency sweep unit that smoothly shifts the pitch at a configurable rate, direction (up/down), and shift amount. The channel mutes if the target frequency goes below 8 or exceeds $7FF.

#### Noise LFSR

The noise channel uses a 15-bit linear-feedback shift register. On each clock, the register shifts right and bits 0 and 1 are XORed into bit 14. The period is selected from a lookup table of 16 values (ranging from 4 to 4068), controlled by the noise period register.

### Frame Sequencer

The APU uses a 4-step frame sequencer driven by the APU clock:

- **Quarter-frame** (steps 3729, 7457, 11186, 14916): Clocks the volume envelope.
- **Half-frame** (steps 7457, 14916): Clocks the length counters and sweep unit.

The full frame period is 14,916 APU cycles (~8.3 ms, or roughly 120 Hz).

### Audio Output

The three channels are mixed with weighting factors and output as mono floating-point samples at 44.1 kHz. The bus accumulates time at the NES master clock rate and emits a new audio sample to the SDL audio callback each time the accumulated time passes one output sample period.

---

## Bus (System Interconnect)

The `Bus` class owns and controls all system components. It decodes the 16-bit CPU address space and routes reads and writes to the correct device.

### Memory Map

| Address Range     | Device    | Description                                      |
|-------------------|-----------|--------------------------------------------------|
| $0000 – $07FF     | CPU RAM   | 2 KB internal work RAM                           |
| $0800 – $1FFF     | CPU RAM   | Mirror of $0000–$07FF                             |
| $2000 – $2007     | PPU       | PPU registers                                    |
| $2008 – $3FFF     | PPU       | Mirrors of $2000–$2007 every 8 bytes             |
| $4000 – $4013     | APU       | APU channel registers                            |
| $4014             | PPU       | OAM DMA trigger                                  |
| $4015             | APU       | Status (read) / channel enable (write)           |
| $4016             | Input     | Controller 1 port                                |
| $4017             | Input/APU | Controller 2 port / APU frame counter            |
| $4020 – $FFFF     | Cartridge | PRG ROM/RAM and mapper registers                 |

### Controller Input

The NES controller uses a shift-register protocol. Writing to $4016 strobes (latches) the current button state into an internal shift register. Each subsequent read of $4016 returns the most significant bit and shifts the register left. The main loop polls the keyboard and populates an 8-bit controller state byte once per frame.

### Interrupt Routing

On each bus clock tick:

- If the PPU has raised an NMI (VBlank), it is cleared and forwarded to the CPU.
- If the cartridge mapper has a pending IRQ (e.g., MMC3 scanline counter), it is cleared and forwarded to the CPU.

---

## Cartridge & Mappers

### iNES File Format

The cartridge loader parses the 16-byte iNES header to extract:

- PRG ROM size (number of 16 KB banks)
- CHR ROM size (number of 8 KB banks)
- Mapper number
- Mirroring mode (horizontal or vertical)
- NES 2.0 extended fields (larger ROM sizes)

If a 512-byte trainer is present, it is skipped. PRG ROM data, CHR ROM data, and any PRG RAM are allocated and stored in the cartridge object.

### Mapper System

A mapper is an object that translates CPU and PPU addresses into offsets into PRG ROM, CHR ROM, or PRG RAM, implementing the bank-switching logic required by different NES cartridge boards. Each mapper implements four core methods:

- **CPU read mapping** — Maps a CPU address to a PRG ROM offset (or directly handles it for mapper registers).
- **CPU write mapping** — Maps a CPU write, typically to a mapper register that reconfigures bank mappings.
- **PPU read mapping** — Maps a PPU address to a CHR ROM/RAM offset.
- **PPU write mapping** — Maps a PPU write, relevant for games using CHR RAM.

### Implemented Mappers

#### Mapper 0 — NROM

The simplest mapper, used by early games (Super Mario Bros., Donkey Kong, Ice Climber). No bank switching:

- **PRG**: Directly mapped 16 KB or 32 KB.
- **CHR**: Directly mapped 8 KB.
- **No mapper registers.**

#### Mapper 1 — MMC1 (Nintendo SxROM)

A versatile mapper used by The Legend of Zelda, Metroid, and many others. Uses a 5-bit serial shift register for register writes:

- **PRG modes**: 32 KB switchable, or 16 KB fixed + 16 KB switchable, in two configurations.
- **CHR modes**: 8 KB switchable, or two independent 4 KB switchable banks.
- **Software-controlled mirroring** (all four modes).
- **Internal reset state**: Fixed bank at $C000 set to the last PRG bank.
- **PRG RAM** at $6000–$7FFF (8 KB).

#### Mapper 2 — UxROM

Used by Mega Man, Castlevania, and Contra. Simple PRG bank switching:

- **PRG**: Switchable 16 KB bank at $8000–$BFFF, fixed last bank at $C000–$FFFF.
- **CHR**: 8 KB RAM (no ROM switching).
- **Mirroring**: From iNES header only.

#### Mapper 3 — CNROM

Used by Gradius, Arkanoid, and others. Simple CHR bank switching:

- **PRG**: Fixed 16 KB or 32 KB.
- **CHR**: 8 KB switchable (0–3 banks) by writing to $8000–$FFFF.
- **Mirroring**: From iNES header only.

#### Mapper 4 — MMC3 (Nintendo TxROM)

The most complex and widely used mapper, found in Super Mario Bros. 3, Mega Man 3, Kirby's Adventure, and many late-era titles. Features:

- **PRG**: Four configurable 8 KB banks. Two are switchable, one is optionally switchable (controlled by PRG bank mode bit), and one is fixed to the last bank.
- **CHR**: Eight 1 KB banks. Banks 0–5 map to PPU $0000–$17FF and banks 6–7 map to PPU $1800–$1FFF, with an inversion mode that swaps the 2 KB and 1 KB groups.
- **Register interface**: Two register pairs — $8000/$8001 for bank select and data, $C000/$C001 for IRQ reload value, $E000/$E001 for IRQ disable/enable.
- **Scanline IRQ counter**: Decrements on each scanline. Fires an IRQ when it reaches zero. This is the mechanism used for split-screen scrolling in SMB3.
- **Software-controlled mirroring**: Horizontal or vertical.
- **PRG RAM**: 8 KB at $6000–$7FFF.

#### Mapper 66 — GxROM

A simple Korean board design:

- **PRG**: 32 KB switchable by writing to $8000–$FFFF.
- **CHR**: 8 KB switchable by the same write.
- **Mirroring**: From iNES header only.

---

## Main Loop

The application entry point initializes SDL2 for video and audio, loads the ROM, and connects the cartridge to the bus. The main loop runs continuously:

1. **Event handling**: Process SDL events (quit, key presses).
2. **Input polling**: Read the keyboard state and populate the controller byte.
3. **Emulation clock**: Do nothing here — the actual CPU/PPU/APU stepping happens inside the SDL audio callback. The audio callback feeds the bus clock until a new audio sample is ready, driving the entire emulation forward.
4. **Frame rendering**: When the PPU signals `frame_complete`, the 256×240 framebuffer is uploaded to an SDL texture (ARGB8888) and presented.

The audio thread and the rendering (main thread) are synchronized implicitly: the audio callback, running on a separate thread, calls the bus clock repeatedly keeping the PPU running, while the main thread waits for the frame flag and then uploads the final frame.
