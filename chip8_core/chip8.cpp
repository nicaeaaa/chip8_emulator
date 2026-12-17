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

    // if (delayTimer > 0) {
    //     --delayTimer;
    // }

    // if (soundTimer > 0) {
    //     --soundTimer;
    // }
}

void Chip8::fetchOpcode() {
    opcode = (memory[pc] << 8) | memory[pc + 1];
    pc += 2;
}

void Chip8::decodeAndExecuteOpcode() {
    // Decode and execute the opcode

    switch (opcode & 0xF000) {
        case 0x0000:
            switch (opcode & 0x00FF) {
                case 0x00E0: // 00E0: Clear the display
                    for (int i = 0; i < GFX_WIDTH * GFX_HEIGHT; ++i) {
                        gfx[i] = 0;
                    }
                    break;

                case 0x00EE: // 00EE: Return from subroutine
                    // if (sp == 0) return; 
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

        case 0x2000:  //2NNN: call to subroutine at NNN
            stack[sp] = pc;
            ++sp;
            pc = opcode & 0x0FFF;
            break;

        case 0x3000: { //skip next instruction if Vx == NN
                uint8_t vx = (opcode & 0x0F00) >> 8;
                uint8_t nn = opcode & 0x00FF;
                if (V[vx] == nn) {
                    pc += 2; // Skip the next instruction
                }
        }
        break;

        case 0x4000: { //skip next instruction if Vx != NN
            uint8_t vx = (opcode & 0x0F00) >> 8;
            uint8_t nn = opcode & 0x00FF;
            if (V[vx] != nn) {
                pc += 2; // Skip the next instruction
            }
        }
        break;

        case 0x5000: { //skip next instruction if Vx == Vy
            uint8_t vx = (opcode & 0x0F00) >> 8;
            uint8_t vy = (opcode & 0x00F0) >> 4;
            if (V[vx] == V[vy]) {
                pc += 2; // Skip the next instruction   
            }
        }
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

        //Arithmetic and logic operations
        case 0x8000: {
            switch (opcode & 0x000F) {
                case 0x0000: { // 8XY0: Set Vx = Vy
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t vy = (opcode & 0x00F0) >> 4;
                    V[vx] = V[vy];
                }
                break;

                case 0x0001: { // 8XY1: OR Vx Vy
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t vy = (opcode & 0x00F0) >> 4;
                    V[vx] = V[vx] | V[vy];
                    //VF_reset: QUIRKS
                    V[0xF] = 0;
                }
                break;

                case 0x0002: { // 8XY2: AND Vx Vy
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t vy = (opcode & 0x00F0) >> 4;
                    V[vx] = V[vx] & V[vy];
                    //VF_reset: QUIRKS
                    V[0xF] = 0;
                }
                break;

                case 0x0003: { // 8XY3 XOR Vx Vy
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t vy = (opcode & 0x00F0) >> 4;
                    V[vx] = V[vx] ^ V[vy];
                    //VF_reset: QUIRKS
                    V[0xF] = 0;
                }
                break;

                case 0x0004: { // 8XY4 ADD Vx Vy
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t vy = (opcode & 0x00F0) >> 4;
                    uint8_t borrow;

                    uint16_t sum = V[vx] + V[vy];
                    if (sum > 255) {
                        borrow = 1;
                    }
                    else {
                        borrow = 0;
                    }

                    V[vx] = sum & 0x00FF;
                    V[0xF] = borrow;
                }
                break;

                case 0x0005: { // 8XY5 SUB Vx Vy
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t vy = (opcode & 0x00F0) >> 4;
                    uint8_t borrow;

                    if (V[vx] >= V[vy]) {
                        borrow = 1;
                    }
                    else {
                        borrow = 0;
                    }
                    V[vx] = V[vx] - V[vy];
                    V[0xF] = borrow;
                }
                break;

                case 0x0006: { // 8XY6 SHR(Right shift 1) Vx 
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t vy = (opcode & 0x00F0) >> 4;
                    // Shifting: QUIRKS
                    V[vx] = V[vy];

                    uint8_t borrow = (V[vx] & 0x0001);

                    V[vx] >>= 1;
                    V[0xF] = borrow;
                }
                break;

                case 0x0007: { // 8XY7 SUBN Vx Vy
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t vy = (opcode & 0x00F0) >> 4;
                    uint8_t borrow;
                    if (V[vx] <= V[vy]) {
                        borrow = 1;
                    }
                    else {
                        borrow = 0;
                    }
                    V[vx] = V[vy] - V[vx];
                    V[0xF] = borrow;
                }
                break;

                case 0x000E: { // 8XYE SHL(Left shift 1) Vx
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t vy = (opcode & 0x00F0) >> 4;
                    // Shifting: QUIRKS
                    V[vx] = V[vy];

                    uint8_t borrow = (V[vx] & ~0x007F) >> 7;
 
                    V[vx] <<=1;
                    V[0xF] = borrow;
                }
                break;
            }
        }
        break;

        case 0x9000: { //skip next instruction if Vx != Vy
            uint8_t vx = (opcode & 0x0F00) >> 8;
            uint8_t vy = (opcode & 0x00F0) >> 4;
            if (V[vx] != V[vy]) {
                pc += 2; // Skip the next instruction   
            }
        }
        break;

        case 0xA000: { // ANNN: set index register I to address NNN
            uint16_t nnn = opcode & 0x0FFF;
            I = nnn;
        }
        break;

        case 0xB000: { // BNNN: jump V0 address
            pc = (opcode & 0x0FFF) + V[0x0];
        }
        break;

        case 0xC000: { // CXNN: RND Vx, byte
            uint8_t vx = (opcode & 0x0F00) >> 8;
            V[vx] = randDist(randGen) & (opcode & 0x00FF);
        }
        break;

        case 0xD000: { //DXYN: draw Vx, Vy, 
            if (!vblank) { //QUIRKS: disp.wait
                pc -= 2;
                break;
            }
            vblank = false;

            uint8_t vx = V[(opcode & 0x0F00) >> 8] % GFX_WIDTH; //QUIRKS: CLIPPING with %
            uint8_t vy = V[(opcode & 0x00F0) >> 4] % GFX_HEIGHT; // same here ^
            uint8_t height = opcode & 0x000F;
            uint8_t pixel;

            V[0xF] = 0; // Reset VF (collision flag)

            for (int yline = 0; yline < height; ++yline) {
                if (vy + yline >= GFX_HEIGHT) break;

                pixel = memory[I + yline];

                for (int xline = 0; xline < 8; ++xline) {
                    if (vx + xline >= GFX_WIDTH) break;

                    if ((pixel & (0x80 >> xline)) != 0) { // Check if the pixel is set
                        int index = (vx + xline) + (vy + yline) * GFX_WIDTH;
                        
                        if (gfx[index] == 1) {
                            V[0xF] = 1; // Set VF to 1 if there is a collision
                        }
                        
                        gfx[index] ^= 1; // XOR the pixel
                    }
                }
            }
        }
        break;

        case 0xE000: {
            switch (opcode & 0x00FF) {
                case 0x009E: { // SKIP if Vx = key
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t k = V[vx];

                    if (keypad[k & 0xF] != 0) {
                        pc += 2;
                    }
                }
                break;

                case 0x00A1: { // SKIP if Vx != key
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t k = V[vx];

                    if (keypad[k & 0xF] == 0) {
                        pc += 2;
                    }
                }
                break;
            }
        }
        break;

        case 0xF000: {
            switch (opcode & 0x00FF) {
                case 0x0007: { // Load Vx = DT
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    V[vx] = delayTimer;
                }
                break;

                //0x000A is key presses
                case 0x000A: { //LD Vx, K
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    if (!waitingKey) {
                        for (int i = 0; i < 16; ++i) {
                            if (keypad[i]) {
                                waitKeyIdx = i;
                                waitingKey = true;
                                break;
                            }
                        }
                    }

                    if (waitingKey && !keypad[waitKeyIdx]) {
                        V[vx] = waitKeyIdx;
                        waitingKey = false;
                    }
                    else {
                        pc -= 2;
                    }
                }
                break;

                case 0x0015: {
                    uint8_t vx = (opcode & 0x0F00) >> 8;

                    delayTimer = V[vx];
                }
                break;

                case 0x0018: {
                    uint8_t vx = (opcode & 0x0F00) >> 8;

                    soundTimer = V[vx];
                }
                break;

                case 0x001E: {
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    I = I + V[vx];
                }
                break;

                case 0x0029: {
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    // change from (V[vx] << 2) + V[vx] to (V[vx] & 0xF) * 5 so value above 0xF doesnt go outside the font
                    I = FONTSET_START_ADDRESS + (V[vx] & 0xF) * 5; // add fontset start address (0x50) since its not at 0x0
                }
                break;

                case 0x0033: {
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t val = V[vx];

                    memory[I + 2] = val % 10;
                    val /= 10;

                    memory[I + 1] = val % 10;
                    val /= 10;

                    memory[I] = val % 10;
                }
                break;

                case 0x0055: { // LD[I] Vx, save V0-Vx to memory at I
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    for (int i = 0; i <= vx; ++i) {
                        memory[i + I] = V[i];
                    }
                    // MEMORY: QUIRKS
                    I += vx + 1;
                }
                break;

                case 0x0065: { // LD Vx [I], load I to V0-Vx
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    for (int i = 0; i <= vx; ++i) {
                        V[i] = memory[i + I];
                    }
                    // MEMORY: QUIRKS
                    I += vx + 1;
                }
                break;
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

//a function to decrement timers
void Chip8::tickTimers() {

    vblank = true;

    if (delayTimer > 0) {
        --delayTimer;
    }

    if (soundTimer > 0) {
        --soundTimer;
    }
}

//reset memory and registers and clear the display
void Chip8::reset() { 
    pc = PROGRAM_START_ADDRESS;
    I = 0;
    opcode = 0;
    sp = 0;

    waitingKey = false;

    vblank = true;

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




