#include <cstdint>
#include <random>
#include <cstddef>

const unsigned int MEMORY_SIZE = 4096;
const unsigned int REGISTER_COUNT = 16;
const unsigned int STACK_SIZE = 16;
const unsigned int GFX_WIDTH = 64;
const unsigned int GFX_HEIGHT = 32;

class Chip8 {
public:
    Chip8(uint32_t seed);
    void emulateCycle();
    bool loadRom(const uint8_t* data, std::size_t size);
    uint8_t keypad[16]{};
    const uint8_t* getGraphics() const { return gfx; };
    void tickTimers(); // so timers dont change every instruction

private:
    void fetchOpcode();
    void decodeAndExecuteOpcode();
    void reset();

    uint8_t memory[MEMORY_SIZE]{};
    uint8_t V[REGISTER_COUNT]{}; //registers    

    uint16_t I;
    uint16_t pc;
    uint16_t opcode;

    uint16_t stack[STACK_SIZE]{};
    uint8_t sp;

    uint8_t gfx[GFX_WIDTH * GFX_HEIGHT]{};

    uint8_t delayTimer;
    uint8_t soundTimer;

    std::default_random_engine randGen;
    std::uniform_int_distribution<unsigned> randDist{0, 255};

};