// #include <cstdio>
// #include "chip8.hpp"

#include <SDL2/SDL.h>
#include <cstdio>
#include <vector>
#include "chip8.hpp"

// bool loadRomFile(Chip8& chip8, const char* path) {
//     std::FILE* f = std::fopen(path, "rb");
//     if (!f) return false;

//     uint8_t buf[MEMORY_SIZE - 0x200 + 1]; // +1 so oversized ROMs get rejected
//     std::size_t n = std::fread(buf, 1, sizeof buf, f);
//     bool ok = !std::ferror(f);
//     std::fclose(f);

//     return ok && chip8.loadRom(buf, n);
// }

// int main(int argc, char** argv) {
//     if (argc < 2) return 1;

//     Chip8 chip8(1234);
//     if (!loadRomFile(chip8, argv[1])) {
//         std::puts("failed to load ROM");
//         return 1;
//     }

//     for (int frame = 0; frame < 600; ++frame) {
//         for (int i = 0; i < 100; ++i) chip8.emulateCycle();
//     }
//     const uint8_t* gfx = chip8.getGraphics();
//     for (unsigned y = 0; y < GFX_HEIGHT; ++y) {
//         for (unsigned x = 0; x < GFX_WIDTH; ++x)
//             std::putchar(gfx[y * GFX_WIDTH + x] ? '#' : '.');
//         std::putchar('\n');
//     }
// }

// #include <SDL2/SDL.h>
// #include <cstdio>
// #include <vector>
// #include "chip8.hpp"

bool loadRomFile(Chip8& chip8, const char* path) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return false;

    uint8_t buf[MEMORY_SIZE - 0x200 + 1]; // +1 so oversized ROMs get rejected
    std::size_t n = std::fread(buf, 1, sizeof buf, f);
    bool ok = !std::ferror(f);
    std::fclose(f);

    return ok && chip8.loadRom(buf, n);
}

static int keyIndex(SDL_Keycode k) {
    switch (k) {
        case SDLK_1: return 0x1; case SDLK_2: return 0x2; case SDLK_3: return 0x3; case SDLK_4: return 0xC;
        case SDLK_q: return 0x4; case SDLK_w: return 0x5; case SDLK_e: return 0x6; case SDLK_r: return 0xD;
        case SDLK_a: return 0x7; case SDLK_s: return 0x8; case SDLK_d: return 0x9; case SDLK_f: return 0xE;
        case SDLK_z: return 0xA; case SDLK_x: return 0x0; case SDLK_c: return 0xB; case SDLK_v: return 0xF;
        default: return -1;
    }
}

int main(int argc, char** argv) {
    if (argc < 2) return 1;
    Chip8 chip8(SDL_GetTicks());
    if (!loadRomFile(chip8, argv[1])) return 1;

    const int SCALE = 12;
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* win = SDL_CreateWindow("CHIP-8", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       chip8.getWidth() * SCALE, chip8.getHeight() * SCALE, 0);
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_PRESENTVSYNC);
    SDL_Texture* tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA8888,
                                         SDL_TEXTUREACCESS_STREAMING, chip8.getWidth(), chip8.getHeight());

    const int CYCLES_PER_FRAME = 11;
    bool running = true;
    Uint32 next = SDL_GetTicks();


    // Track current texture dimensions
    unsigned texW = chip8.getWidth();
    unsigned texH = chip8.getHeight();
    std::vector<uint32_t> pixels(texW * texH);

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
                if (e.key.keysym.sym == SDLK_BACKSPACE) {
                    chip8.reset();
                    if (!loadRomFile(chip8, argv[1])) return 1;

                }
                else {
                    int k = keyIndex(e.key.keysym.sym);
                    if (k >= 0) chip8.setKey(k, e.type == SDL_KEYDOWN);
                }
            }
        }

        for (int i = 0; i < CYCLES_PER_FRAME; ++i) chip8.emulateCycle();
        chip8.tickTimers();

        // Check if CHIP-8 switched between lores (64x32) and hires (128x64)
        if (chip8.getWidth() != texW || chip8.getHeight() != texH) {
            texW = chip8.getWidth();
            texH = chip8.getHeight();
            pixels.resize(texW * texH);

            SDL_DestroyTexture(tex);
            tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA8888,
                                    SDL_TEXTUREACCESS_STREAMING, texW, texH);
        }

        uint32_t pixels[chip8.getWidth() * chip8.getHeight()];
        const uint8_t* g = chip8.getGraphics();

        for (unsigned i = 0; i < texW * texH; ++i)
            pixels[i] = g[i] ? 0xFFFFFFFF : 0x000000FF;

        SDL_UpdateTexture(tex, nullptr, pixels, texW * sizeof(uint32_t));
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, nullptr, nullptr);
        SDL_RenderPresent(ren);

        // pace to ~60 Hz even if vsync is off
        next += 16;
        Uint32 now = SDL_GetTicks();
        if (next > now) SDL_Delay(next - now); else next = now;
    }
    SDL_Quit();
    return 0;
}