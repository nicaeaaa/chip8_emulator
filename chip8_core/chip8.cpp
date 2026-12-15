// main chip8 core implementation
/**
 * Need: Implement the CHIP-8 virtual machine logic
 * Parts:
 * registers, memory, index register, program counter, stack, timers, and input handling.
 */

#include "chip8.hpp"
#include <cstdint>
#include <cstring>

const unsigned int FONTSET_SIZE = 80;
const unsigned int FONTSET_START_ADDRESS = 0x50;
const unsigned int PROGRAM_START_ADDRESS = 0x200;

uint8_t fontset[FONTSET_SIZE] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
    0x20, 0x60, 0x20, 0x20, 0x70, // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
    0x90, 0x90, 0xF0, 0x10, 0x10, // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
    0xF0, 0x10, 0x20, 0x40, 0x40, // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90, // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
    0xF0, 0x80, 0x80, 0x80, 0xF0, // C
    0xE0, 0x90, 0x90, 0x90, 0xE0, // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
    0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

Chip8::Chip8(uint32_t seed): randGen(seed), randDist{0, 255} {
    // pc = PROGRAM_START_ADDRESS; // Program counter starts at 0x200
    // I = 0;      // Index register starts at 0
    // sp = 0;     // Stack pointer starts at 0
    // opcode = 0;

    reset(); // Reset the Chip8 system

    for (int i = 0; i < FONTSET_SIZE; ++i) { //0x50 - 0x9F
        memory[i + FONTSET_START_ADDRESS] = fontset[i]; // Load fontset into memory
    }

    // delayTimer = 0;
    // soundTimer = 0;

};

void Chip8::emulateCycle() {
    fetchOpcode();
    decodeAndExecuteOpcode();
}

void Chip8::fetchOpcode() {
    opcode = (memory[pc] << 8) | memory[pc + 1];
    pc += 2;
}

void Chip8::decodeAndExecuteOpcode() {
    // Decode and execute the opcode

    switch (opcode & 0xF000) { //goal: 0x00E0 0x00EE, 1NNN, 6XNN, 7XNN, ANNN, DXYN
        case 0x0000:
            switch (opcode & 0x00FF) {
                case 0x00E0: // 00E0: Clear the display
                    for (int i = 0; i < GFX_WIDTH * GFX_HEIGHT; ++i) {
                        gfx[i] = 0;
                    }
                    break;

                case 0x00EE: // 00EE: Return from subroutine
                    --sp;
                    pc = stack[sp];
                    break;

                // default:
                //     printf("Unknown opcode [0x0000]: 0x%X\n", opcode);
            }
            break;
        
        case 0x1000: // 1NNN: jump address
            pc = opcode & 0x0FFF;
            // printf("Jumping to address: 0x%X\n", pc);
            break;

        case 0x6000: { // 6XNN: set register vx to NN
            uint8_t vx = (opcode & 0x0F00) >> 8;
            uint8_t nn = opcode & 0x00FF;
            V[vx] = nn;
        }
        break;

        case 0x7000: { // 7XNN: add NN to register vx
            uint8_t vx = (opcode & 0x0F00) >> 8;
            uint8_t nn = opcode & 0x00FF;
            V[vx] += nn;
        }
        break;

        case 0xA000: { // ANNN: set index register I to address NNN
            uint16_t nnn = opcode & 0x0FFF;
            I = nnn;
        }
        break;

        case 0xD000: { //DXYN: draw Vx, Vy, 
            uint8_t vx = V[(opcode & 0x0F00) >> 8];
            uint8_t vy = V[(opcode & 0x00F0) >> 4];
            uint8_t height = opcode & 0x000F;
            uint8_t pixel;

            V[0xF] = 0; // Reset VF (collision flag)

            for (int yline = 0; yline < height; ++yline) {
                pixel = memory[I + yline];

                for (int xline = 0; xline < 8; ++xline) {
                    if ((pixel & (0x80 >> xline)) != 0) { // Check if the pixel is set
                        int x = (vx + xline) % GFX_WIDTH;
                        int y = (vy + yline) % GFX_HEIGHT;
                        int index = x + (y * GFX_WIDTH);
                        
                        if (gfx[index] == 1) {
                            V[0xF] = 1; // Set VF to 1 if there is a collision
                        }
                        
                        gfx[index] ^= 1; // XOR the pixel
                    }
                }
            }
        }
        break;
    }
}

bool Chip8::loadRom(const uint8_t* data, std::size_t size) {
    if (data == nullptr || size == 0 || size > (MEMORY_SIZE - PROGRAM_START_ADDRESS)) {
        // printf("Error: ROM data is null.\n");
        return false;
    }

    reset(); // Reset the Chip8 system before loading a new ROM

    std::memcpy(&memory[PROGRAM_START_ADDRESS], data, size);
    return true;
}

//reset memory and registers and clear the display
void Chip8::reset() { 
    pc = PROGRAM_START_ADDRESS;
    I = 0;
    opcode = 0;
    sp = 0;

    // Clear the display
    for (int i = 0; i < GFX_WIDTH * GFX_HEIGHT; ++i) {
        gfx[i] = 0;
    }

    // Clear registers
    for (int i = 0; i < REGISTER_COUNT; ++i) {
        V[i] = 0;
    }

    // Clear the stack
    for (int i = 0; i < STACK_SIZE; ++i) {
        stack[i] = 0;
    }

    // Clear all unreserved memory (0x200 - 0xFFF)
    for (int i = PROGRAM_START_ADDRESS; i < MEMORY_SIZE; ++i) {
        memory[i] = 0;
    }


    delayTimer = 0;
    soundTimer = 0;

}




