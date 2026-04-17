#include "chip8.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdbool.h>


int main(int argc, char* argv[])
{
    if(argc < 2)
    {
        printf("Please include the ROM file in quotation marks");
        return -1;
    }

    Chip8 chip8;
    Chip8Init(&chip8);
    LoadROM(&chip8, argv[1]);

    if(!SDL_Init(SDL_INIT_VIDEO))
    {
        printf("SDL_INIT error: %s\n",SDL_GetError());
        return -1;
    }

    int scale = 10;
    SDL_Window* window = SDL_CreateWindow("Chip-8 Emulator",64*scale,32*scale, 0);
    if(!window)
    {
        printf("Window error: %s\n",SDL_GetError());
        SDL_Quit();
        return -1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, NULL);
    if(!renderer)
    {
        printf("Renderer error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    SDL_Texture* texture = SDL_CreateTexture(
        renderer, 
        SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
        64, 32);

    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

    uint32_t screenPixels[32*64];

    bool running= true;

    SDL_Event event;

    int cyclesPerFrame = 5;
    uint32_t lastTick = SDL_GetTicks();

    while (running)
    {
        while(SDL_PollEvent(&event))
        {
            if(event.type == SDL_EVENT_QUIT)
            {
                running = false;
            }

            if(event.type == SDL_EVENT_KEY_DOWN ||SDL_EVENT_KEY_UP)
            {
                uint8_t isDown = (event.type == SDL_EVENT_KEY_DOWN) ? 1: 0;

                switch (event.key.scancode) {
                    case SDL_SCANCODE_1: chip8.keypad[0x1] = isDown; break;
                    case SDL_SCANCODE_2: chip8.keypad[0x2] = isDown; break;
                    case SDL_SCANCODE_3: chip8.keypad[0x3] = isDown; break;
                    case SDL_SCANCODE_4: chip8.keypad[0xC] = isDown; break;

                    case SDL_SCANCODE_Q: chip8.keypad[0x4] = isDown; break;
                    case SDL_SCANCODE_W: chip8.keypad[0x5] = isDown; break;
                    case SDL_SCANCODE_E: chip8.keypad[0x6] = isDown; break;
                    case SDL_SCANCODE_R: chip8.keypad[0xD] = isDown; break;

                    case SDL_SCANCODE_A: chip8.keypad[0x7] = isDown; break;
                    case SDL_SCANCODE_S: chip8.keypad[0x8] = isDown; break;
                    case SDL_SCANCODE_D: chip8.keypad[0x9] = isDown; break;
                    case SDL_SCANCODE_F: chip8.keypad[0xE] = isDown; break;

                    case SDL_SCANCODE_Z: chip8.keypad[0xA] = isDown; break;
                    case SDL_SCANCODE_X: chip8.keypad[0x0] = isDown; break;
                    case SDL_SCANCODE_C: chip8.keypad[0xB] = isDown; break;
                    case SDL_SCANCODE_V: chip8.keypad[0xF] = isDown; break;
                    
                    case SDL_SCANCODE_ESCAPE: running = false; break;
                    default: break;
                }
            }
        }
            uint32_t currentTick = SDL_GetTicks();
            uint32_t deltaTime = currentTick - lastTick;

            if(deltaTime > 16)
            {
                lastTick = currentTick;

                for(int i = 0; i< cyclesPerFrame; ++i)
                {
                    Cycle(&chip8);
                }
                if (chip8.delayTimer > 0) --chip8.delayTimer;
                if (chip8.soundTimer > 0) --chip8.soundTimer;


                for(int i = 0; i< (32*64); ++i)
                {
                    if(chip8.video[i] == 1)
                    {
                        screenPixels[i] = 0xFFFFFFFF;
                    }
                    else
                    {
                        screenPixels[i] = 0xFF000000;
                    }
                }

                SDL_UpdateTexture(texture, NULL, screenPixels, 64 * sizeof(uint32_t));
                SDL_RenderClear(renderer);
                SDL_RenderTexture(renderer, texture, NULL, NULL);
                SDL_RenderPresent(renderer);
            }else
            {
                SDL_Delay(1);
            }

        SDL_Delay(2);
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
    
    
}