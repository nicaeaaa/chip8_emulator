#include <cstdio>
#include "chip8.hpp"

bool loadRomFile(Chip8& chip8, const char* path) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return false;

    uint8_t buf[MEMORY_SIZE - 0x200 + 1]; // +1 so oversized ROMs get rejected
    std::size_t n = std::fread(buf, 1, sizeof buf, f);
    bool ok = !std::ferror(f);
    std::fclose(f);

    return ok && chip8.loadRom(buf, n);
}

int main(int argc, char** argv) {
    if (argc < 2) return 1;

    Chip8 chip8(1234);
    if (!loadRomFile(chip8, argv[1])) {
        std::puts("failed to load ROM");
        return 1;
    }

    for (int frame = 0; frame < 600; ++frame) {
        for (int i = 0; i < 100; ++i) chip8.emulateCycle();
    }
    const uint8_t* gfx = chip8.getGraphics();
    for (unsigned y = 0; y < GFX_HEIGHT; ++y) {
        for (unsigned x = 0; x < GFX_WIDTH; ++x)
            std::putchar(gfx[y * GFX_WIDTH + x] ? '#' : '.');
        std::putchar('\n');
    }
}