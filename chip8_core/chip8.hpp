#pragma once

#include <cstdint>
#include <random>
#include <cstddef>

const uint16_t MEMORY_SIZE = 4096;
const uint16_t REGISTER_COUNT = 16;
const uint16_t STACK_SIZE = 16;
const uint16_t GFX_WIDTH = 64;
const uint16_t GFX_HEIGHT = 32;
const uint16_t GFX_WIDTH_HI = 128;
const uint16_t GFX_HEIGHT_HI = 64;

struct Quirks {
    bool vf_reset = true; // true for chip8 (8XY1, 8XY2, 8XY3)
    bool mem_inc = true; // true for chip (FX55, FX66)
    bool disp_wait = true; // true for chip8 (DXYN)
    bool clipping = true; // true for both (DXYN)
    bool shift_inplace = false; // false for chip8 (8XY6, 8XYE)
    bool jumping = false; //false for chip8 (BNNN)
};


class Chip8 {
public:
    Chip8(uint32_t seed);
    void emulateCycle();
    bool loadRom(const uint8_t* data, std::size_t size);
    void reset();
    void clear_display();
    const uint8_t* getGraphics() const { return gfx; };
    void setKey(uint8_t key, bool pressed) { if (key < 16) keypad[key] = pressed; }
    void tickTimers(); // so timers dont change every instruction

    bool isHalted() const { return halted; };

    //manual toggling for tests
    Quirks chip8_quirk;
    Quirks schip_quirk = {false, false, false, true, true, true};

    Quirks quirks = schip_quirk;

    uint16_t getWidth() const { return curr_width; };
    uint16_t getHeight() const { return curr_height; }; 

private:
    void fetchOpcode();
    void decodeAndExecuteOpcode();

    uint8_t memory[MEMORY_SIZE]{};
    uint8_t V[REGISTER_COUNT]{}; //registers    

    uint8_t RPL[REGISTER_COUNT]{}; // RPL flags
    bool halted = false;

    uint16_t I;
    uint16_t pc;
    uint16_t opcode;

    uint16_t stack[STACK_SIZE]{};
    uint8_t sp;

    uint8_t keypad[16]{};
    bool waitingKey = false;
    uint8_t waitKeyIdx = 0;

    uint8_t gfx[GFX_WIDTH_HI * GFX_HEIGHT_HI]{};
    bool vblank;
    bool is_hires = false;
    uint16_t curr_width = GFX_WIDTH;
    uint16_t curr_height = GFX_HEIGHT;

    uint8_t delayTimer;
    uint8_t soundTimer;

    std::default_random_engine randGen;
    std::uniform_int_distribution<unsigned> randDist{0, 255};

};