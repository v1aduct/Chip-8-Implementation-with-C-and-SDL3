#ifndef CHIP8_H
#define CHIP8_H

#include <stdint.h>

typedef struct{
    uint8_t memory[4096];
    uint8_t V[16];
    uint16_t index;
    uint16_t pc;
    uint16_t stack[16];
    uint8_t sp;
    uint8_t delayTimer;
    uint8_t soundTimer;
    uint8_t keypad[16];
    uint32_t video[64*32];
    uint16_t opcode;


}Chip8;

void Chip8Init(Chip8* chip8);
void LoadROM(Chip8* chip8, const char* filename);
void Cycle(Chip8* chip8);

#endif