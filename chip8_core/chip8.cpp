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
const unsigned int HIFONTSET_SIZE = 100;
const unsigned int FONTSET_START_ADDRESS = 0x50;
const unsigned int FONTSET2_START_ADDRESS = 0xA0;
const unsigned int PROGRAM_START_ADDRESS = 0x200;

static const uint8_t fontset[FONTSET_SIZE] = {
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

static const uint8_t fontset2[HIFONTSET_SIZE] = {
    0x00, 0x3C, 0x42, 0x42, 0x42, 0x42, 0x42, 0x42, 0x3C, 0x00, // 0
    0x00, 0x08, 0x38, 0x08, 0x08, 0x08, 0x08, 0x08, 0x3E, 0x00, // 1
    0x00, 0x38, 0x44, 0x04, 0x08, 0x10, 0x20, 0x44, 0x7C, 0x00, // 2
    0x00, 0x38, 0x44, 0x04, 0x18, 0x04, 0x04, 0x44, 0x38, 0x00, // 3
    0x00, 0x0C, 0x14, 0x24, 0x24, 0x7E, 0x04, 0x04, 0x0E, 0x00, // 4
    0x00, 0x3E, 0x20, 0x20, 0x3C, 0x02, 0x02, 0x42, 0x3C, 0x00, // 5
    0x00, 0x0E, 0x10, 0x20, 0x3C, 0x22, 0x22, 0x22, 0x1C, 0x00, // 6
    0x00, 0x7E, 0x42, 0x02, 0x04, 0x04, 0x08, 0x08, 0x08, 0x00, // 7
    0x00, 0x3C, 0x42, 0x42, 0x3C, 0x42, 0x42, 0x42, 0x3C, 0x00, // 8
    0x00, 0x3C, 0x42, 0x42, 0x42, 0x3E, 0x02, 0x04, 0x78, 0x00, // 9    
};

Chip8::Chip8(uint32_t seed): randGen(seed), randDist{0, 255} {
    // pc = PROGRAM_START_ADDRESS; // Program counter starts at 0x200
    // I = 0;      // Index register starts at 0
    // sp = 0;     // Stack pointer starts at 0
    // opcode = 0;

    reset(); // Reset the Chip8 system

    for (unsigned int i = 0; i < FONTSET_SIZE; ++i) { //0x50 - 0x9F
        memory[i + FONTSET_START_ADDRESS] = fontset[i]; // Load fontset into memory
    }

    for (unsigned int i = 0; i < HIFONTSET_SIZE; ++i) {
        memory[i + FONTSET2_START_ADDRESS] = fontset2[i]; // Load Big font into memory
    }

    // delayTimer = 0;
    // soundTimer = 0;

};

void Chip8::emulateCycle() {
    if (halted) return;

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
    pc &= 0xFFF;
    opcode = (memory[pc & 0xFFF] << 8) | memory[(pc + 1) & 0xFFF];
    pc += 2;
}

void Chip8::decodeAndExecuteOpcode() {
    // Decode and execute the opcode

    switch (opcode & 0xF000) {
        case 0x0000:
            if ((opcode & 0xFFF0) == 0x00C0) { // 00CN: Scroll down
                uint8_t n = (opcode & 0x000F);
                std::memmove(&gfx[n * curr_width], &gfx[0], (curr_height - n) * curr_width);
                std::memset(&gfx[0], 0, n * curr_width);
                break;
            }
            switch (opcode) {
                case 0x00E0: // 00E0: Clear the display
                    clear_display();
                    break;

                case 0x00EE: // 00EE: Return from subroutine
                    if (sp == 0) {
                        halted = true;
                        break;
                    } 

                    --sp;
                    pc = stack[sp];
                    break;

                case 0x00FB: { // 00FB: Scroll right
                    for (uint16_t j = 0; j < curr_height; ++j) {
                        uint8_t *row = &gfx[j * curr_width];
                        std::memmove(row + 4, row, curr_width - 4);
                        std::memset(row, 0, 4);
                    }
                }
                break;

                case 0x00FC: { // 00FC: Scroll left
                    for (uint16_t j = 0; j < curr_height; ++j) {
                        uint8_t *row = &gfx[j * curr_width];
                        std::memmove(row, row + 4, curr_width - 4);
                        std::memset(row + curr_width - 4, 0, 4);
                    }
                }
                break;

                case 0x00FE: // 00FE: Low-res mode
                    is_hires = false;
                    curr_width = GFX_WIDTH;
                    curr_height = GFX_HEIGHT;
                    clear_display();
                    break;

                case 0x00FD: // exit
                    halted = true;
                    break;

                case 0x00FF: // 00FF: Hi-res mode 
                    is_hires = true;
                    curr_width = GFX_WIDTH_HI;
                    curr_height = GFX_HEIGHT_HI;
                    clear_display();
                    break;
            }
            break;
        
        case 0x1000: // 1NNN: jump address
            pc = opcode & 0x0FFF;
            // printf("Jumping to address: 0x%X\n", pc);
            break;

        case 0x2000:  //2NNN: call to subroutine at NNN
            if (sp >= STACK_SIZE) {
                halted = true;
                break;
            }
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
                    if (quirks.vf_reset) V[0xF] = 0;
                }
                break;

                case 0x0002: { // 8XY2: AND Vx Vy
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t vy = (opcode & 0x00F0) >> 4;
                    V[vx] = V[vx] & V[vy];
                    //VF_reset: QUIRKS
                    if (quirks.vf_reset) V[0xF] = 0;
                }
                break;

                case 0x0003: { // 8XY3 XOR Vx Vy
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t vy = (opcode & 0x00F0) >> 4;
                    V[vx] = V[vx] ^ V[vy];
                    //VF_reset: QUIRKS
                    if (quirks.vf_reset) V[0xF] = 0;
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
                    if (!quirks.shift_inplace) V[vx] = V[vy];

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
                    if (!quirks.shift_inplace) V[vx] = V[vy];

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
            uint8_t x = (opcode & 0x0F00) >> 8;
            
            pc = ((opcode & 0x0FFF) + (quirks.jumping ? V[x] : V[0x0])) & 0xFFF;
        }
        break;

        case 0xC000: { // CXNN: RND Vx, byte
            uint8_t vx = (opcode & 0x0F00) >> 8;
            V[vx] = randDist(randGen) & (opcode & 0x00FF);
        }
        break;

        case 0xD000: { //DXYN: draw Vx, Vy ; DXY0
            if (quirks.disp_wait && !vblank) { //QUIRKS: disp.wait
                pc -= 2;
                break;
            }
            vblank = false;

            uint8_t vx = V[(opcode & 0x0F00) >> 8] % curr_width; //QUIRKS: CLIPPING with %: CHANGE LOGIC HERE IF IMPLEMENTING XOCHIP
            uint8_t vy = V[(opcode & 0x00F0) >> 4] % curr_height; // same here ^
            uint8_t height = opcode & 0x000F;
            // uint8_t pixel;

            V[0xF] = 0; // Reset VF (collision flag)

            const int rows = (height == 0) ? 16 : height;
            const int cols = (height == 0) ? 16 : 8;

            for (int yline = 0; yline < rows; ++yline) {
                if (vy + yline >= curr_height) break;

                uint16_t row = (height == 0) ? (memory[(I + yline * 2) & 0xFFF] << 8) | memory[(I + yline * 2 + 1) & 0xFFF] : memory[(I + yline) & 0xFFF] << 8;

                for (int xline = 0; xline < cols; ++xline) {
                    if (vx + xline >= curr_width) break;

                    if (row & (0x8000 >> xline)) { // Check if the pixel is set
                        int index = (vx + xline) + (vy + yline) * curr_width;

                        if (gfx[index] == 1) {
                            V[0xF] = 1; // Set VF to 1 if there is a collision
                        }

                        gfx[index] ^= 1; //XOR the pixel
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

                case 0x0030: { // BIG FONT
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    I = FONTSET2_START_ADDRESS + (V[vx] & 0xF) * 10;
                }
                break;

                case 0x0033: { // BCD
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    uint8_t val = V[vx];

                    memory[(I + 2) & 0xFFF] = val % 10;
                    val /= 10;

                    memory[(I + 1) & 0xFFF] = val % 10;
                    val /= 10;

                    memory[I & 0xFFF] = val % 10;
                }
                break;

                case 0x0055: { // LD[I] Vx, save V0-Vx to memory at I
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    for (uint16_t i = 0; i <= vx; ++i) {
                        memory[(i + I) & 0xFFF] = V[i];
                    }
                    // MEMORY: QUIRKS
                    if (quirks.mem_inc) I = (I + vx + 1) & 0xFFF;
                }
                break;

                case 0x0065: { // LD Vx [I], load I to V0-Vx
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    for (uint16_t i = 0; i <= vx; ++i) {
                        V[i] = memory[(i + I) & 0xFFF];
                    }
                    // MEMORY: QUIRKS
                    if (quirks.mem_inc) I = (I + vx + 1) & 0xFFF;
                }
                break;

                case 0x0075: { // Save user/RPL flags
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    for (int i = 0; i <= vx; ++i) {
                        RPL[i] = V[i]; 
                    }
                }
                break;

                case 0x0085: { // Load user/RPL flags
                    uint8_t vx = (opcode & 0x0F00) >> 8;
                    for (int i = 0; i <= vx; ++i) {
                        V[i] = RPL[i];
                    }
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
    is_hires = false;
    curr_width = GFX_WIDTH;
    curr_height = GFX_HEIGHT;

    // Clear the display
    clear_display();
    // for (int i = 0; i < GFX_WIDTH * GFX_HEIGHT; ++i) {
    //     gfx[i] = 0;
    // }

    // Clear registers
    for (uint16_t i = 0; i < REGISTER_COUNT; ++i) {
        V[i] = 0;
    }

    // Clear the stack
    for (uint16_t i = 0; i < STACK_SIZE; ++i) {
        stack[i] = 0;
    }

    // Clear all unreserved memory (0x200 - 0xFFF)
    for (int i = PROGRAM_START_ADDRESS; i < MEMORY_SIZE; ++i) {
        memory[i] = 0;
    }

    halted = false;

    delayTimer = 0;
    soundTimer = 0;

}

// Clear the display
void Chip8::clear_display() {
    // Clear the display
    for (int i = 0; i < (GFX_WIDTH * 2) * (GFX_HEIGHT * 2); ++i) {
        gfx[i] = 0;
    }    
}




