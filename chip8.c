#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>
#include "chip8.h"

#define START_ADDRESS 0x200

#define FONTSET_SIZE 80
#define FONTSET_START_ADDRESS 0x50

const uint8_t fontset[FONTSET_SIZE] =
{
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
void Chip8Init(Chip8* chip8)
{
    chip8->pc = START_ADDRESS;

    chip8->opcode = 0;
    chip8->index = 0;
    chip8->sp = 0;

    memset(chip8->memory,0,sizeof(chip8->memory));
    memset(chip8->stack,0,sizeof(chip8->stack));
    memset(chip8->keypad, 0, sizeof(chip8->keypad));
    memset(chip8->V, 0 , sizeof(chip8->V));
    memset(chip8->video,0,sizeof(chip8->video));

    for(unsigned int i = 0; i < FONTSET_SIZE; ++i)
    {
        chip8->memory[FONTSET_START_ADDRESS + i] = fontset[i];
    }
}

void LoadROM(Chip8* chip8, const char* filename)
{
    FILE* file = fopen(filename, "rb");

    if(file!=NULL)
    {
        fseek(file,0,SEEK_END);
        long size = ftell(file);

        fseek(file,0,SEEK_SET);

        char* buffer = (char*)malloc(size);

        fread(buffer, 1, size, file);
        fclose(file);

        for(long i = 0; i < size; ++i)
        {
            chip8->memory[START_ADDRESS + i] = buffer[i];
        }

        free(buffer);
    }
}

void Cycle(Chip8* chip8)
{
    chip8->opcode = (chip8->memory[chip8->pc] << 8 | chip8->memory[chip8->pc + 1]);

    printf("PC: 0x%04X | Opcode: 0x%04X\n", chip8->pc, chip8->opcode);
    chip8->pc += 2;

    switch (chip8->opcode & 0xF000u)//mask first character
    {
    case 0x0000u:{
        switch (chip8->opcode & 0x00FFu)
        {
        case 0x00E0: //Clear Display
            memset(chip8->video,0,sizeof(chip8->video));
            break;
        case 0x00EE: // RET 
            --chip8->sp;
            chip8->pc = chip8->stack[chip8->sp];
            break;
        default:
            break;
        }
        break;
    }
    case 0x1000u://JP addr
    {
        chip8->pc = (chip8->opcode & 0x0FFFu);
        break;
    }    
    case 0x2000u://CALL addr
    {
        chip8->stack[chip8->sp] = chip8->pc; 
        ++chip8->sp;
        chip8->pc = (chip8->opcode & 0x0FFFu);
        break;  
    }    
    case 0x3000u://SE Vx, byte
    {
        uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;
        uint8_t byte = (chip8->opcode & 0x00FFu);

        if(chip8->V[vIndex] == byte)
        {
            chip8->pc += 2;
        }
        break;
    }    
    case 0x4000u://SNE Vx, byte
    {
        uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;
        uint8_t byte = (chip8->opcode & 0x00FFu);

        if(chip8->V[vIndex] != byte)
        {
            chip8->pc += 2;
        }
        break;
    }
    case 0x5000u://SE Vx, Vy
    {
        uint8_t vIndex1 = (chip8->opcode & 0x0F00u) >> 8u;
        uint8_t vIndex2 = (chip8->opcode & 0x00F0u) >> 4u;

        if(chip8->V[vIndex1] == chip8->V[vIndex2])
        {
            chip8->pc += 2;
        }
        break;
    }
    case 0x6000u://LD Vx, byte
    {
        uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;
        uint8_t val = (chip8->opcode & 0x00FFu);

        chip8->V[vIndex] = val;
        break;
    }
    case 0x7000u://ADD Vx, byte
    {
        uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;
        uint8_t val = (chip8->opcode & 0x00FFu);

        chip8->V[vIndex] += val;
        break;
    }
    case 0x8000u:
    {
        switch (chip8->opcode & 0x000Fu)
        {
        case 0x0000://LD Vx, Vy
        {
            uint8_t vIndex1 = (chip8->opcode & 0x0F00u) >> 8u;
            uint8_t vIndex2 = (chip8->opcode & 0x00F0u) >> 4u;

            chip8->V[vIndex1] = chip8->V[vIndex2];
            break;
        }
        case 0x0001://OR Vx, Vy
        {
            uint8_t vIndex1 = (chip8->opcode & 0x0F00u) >> 8u;
            uint8_t vIndex2 = (chip8->opcode & 0x00F0u) >> 4u;

            chip8->V[vIndex1] |= chip8->V[vIndex2];
            break;      
        }
        case 0x0002://AND Vx, Vy
        {
            uint8_t vIndex1 = (chip8->opcode & 0x0F00u) >> 8u;
            uint8_t vIndex2 = (chip8->opcode & 0x00F0u) >> 4u;

            chip8->V[vIndex1] &= chip8->V[vIndex2];
            break;     
        }
        case 0x0003://XOR Vx, Vy
        {
            uint8_t vIndex1 = (chip8->opcode & 0x0F00u) >> 8u;
            uint8_t vIndex2 = (chip8->opcode & 0x00F0u) >> 4u;

            chip8->V[vIndex1] ^= chip8->V[vIndex2];
            break;   
        }
        case 0x0004://ADD Vx, Vy
        {
            uint8_t vIndex1 = (chip8->opcode & 0x0F00u) >> 8u;
            uint8_t vIndex2 = (chip8->opcode & 0x00F0u) >> 4u;

            uint16_t sum = chip8->V[vIndex1] + chip8->V[vIndex2];
            if(sum>255u)
            {
                chip8->V[15] = 1;
            }
            else
            {
                chip8->V[15] = 0;
            }

            chip8->V[vIndex1] = (sum & 0xFFu);
            break;   
        }
        case 0x0005://SUB Vx, Vy
        {
            uint8_t vIndex1 = (chip8->opcode & 0x0F00u) >> 8u;
            uint8_t vIndex2 = (chip8->opcode & 0x00F0u) >> 4u;

            if(chip8->V[vIndex1] > chip8->V[vIndex2])
            {
                chip8->V[15] = 1;
            }
            else
            {
                chip8->V[15] = 0;
            }

            chip8->V[vIndex1] -= chip8->V[vIndex2];
            break;

        }
        case 0x0006://SHR Vx {, Vy}
        {
            uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;


            chip8->V[15] = (chip8->V[vIndex] & 0x1u);

            chip8->V[vIndex] >>= 1;
            break;

        }
        case 0x0007://SUBN Vx, Vy
        {
            uint8_t vIndex1 = (chip8->opcode & 0x0F00u) >> 8u;
            uint8_t vIndex2 = (chip8->opcode & 0x00F0u) >> 4u;

            if(chip8->V[vIndex2] > chip8->V[vIndex1])
            {
                chip8->V[15] = 1;
            }
            else
            {
                chip8->V[15] = 0;
            }

            chip8->V[vIndex1] = chip8->V[vIndex2] - chip8->V[vIndex1];
            break;
        }
        case 0x000E://SHL Vx {, Vy}
        {
            uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;


            chip8->V[15] = (chip8->V[vIndex] & 0x80u) >> 7;

            chip8->V[vIndex] <<= 1;
            break;
        }
        default:
            break;
        }
        break;
    }
    case 0x9000u://SNE Vx, Vy
    {
        uint8_t vIndex1 = (chip8->opcode & 0x0F00u) >> 8u;
        uint8_t vIndex2 = (chip8->opcode & 0x00F0u) >> 4u;

        if(chip8->V[vIndex1] != chip8->V[vIndex2])
        {
            chip8->pc += 2;
        }
        break;
    }
    case 0xA000u://LD I, addr
    {
        chip8->index = (chip8->opcode & 0x0FFF);
        break;
    }
    case 0xB000u://JP V0, addr
    {
        chip8->pc = (chip8->opcode & 0x0FFFu) + chip8->V[0];
        break;
    }
    case 0xC000u:
    {
        uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;
        uint8_t rando = rand()%256;
        uint8_t RND = rando & (chip8->opcode & 0x00FFu);

        chip8->V[vIndex] = RND;
        break;
    }
    case 0xD000u://DRW Vx, Vy, nibble
    {   
        uint8_t vIndex1 = (chip8->opcode & 0x0F00u) >> 8u;
        uint8_t vIndex2 = (chip8->opcode & 0x00F0u) >> 4u;
        uint8_t height = (chip8->opcode & 0x000Fu);


        uint8_t x_pos = chip8->V[vIndex1] % 64;
        uint8_t y_pos = chip8->V[vIndex2] % 32;

        chip8->V[15] = 0;

        for(int row = 0; row < height; ++row)
        {
            uint8_t sprite_byte = chip8->memory[chip8->index + row];

            for(int col= 0; col<8; ++col)
            {
                uint8_t sprite_pixel = sprite_byte & (0x80 >> col);

                uint8_t xScreen = x_pos + col;
                uint8_t yScreen = y_pos + row;

                if(xScreen >= 64 || yScreen >= 32)
                {
                    continue;
                }

                uint16_t screenPos = (yScreen * 64) + xScreen;

                if(sprite_pixel != 0)
                {
                    if(chip8->video[screenPos] == 1)
                    {
                        chip8->V[15] = 1;
                    }

                    chip8->video[screenPos] ^= 1;
                }

            }
        }
        break;
    }
    case 0xE000u:
    {
        switch (chip8->opcode & 0x00FF)
        {
        case 0x009E://SKP Vx
        {
            uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;

            uint8_t key = chip8->V[vIndex];

            if(chip8->keypad[key])
            {
                chip8->pc +=2;
            }
            break;
        }
        case 0x00A1://SKPN Vx
        {
            uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;

            uint8_t key = chip8->V[vIndex];

            if(!(chip8->keypad[key]))
            {
                chip8->pc +=2;
            }
            break;
        }
        default:
            break;
        }
        break;
    }
    case 0xF000u:
    {
        switch (chip8->opcode & 0x00FF)
        {
        case 0x0007u:// LD Vx, DT
        {
            uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;
            chip8->V[vIndex] = chip8->delayTimer;
            break;
        }
        case 0x000Au:// LD Vx, K
        {
            uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;
            bool key_pressed = false;

            for (int i = 0; i < 16; ++i)
            {
                if (chip8->keypad[i])
                {
                    chip8->V[vIndex] = i;
                    key_pressed = true;
                    break;
                }
            }

            if (!key_pressed)
            {
                chip8->pc -= 2;
            }
            break;
        }
        case 0x0015u:// LD DT, Vx
        {
            uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;
            chip8->delayTimer =  chip8->V[vIndex];
            break;
        }
        case 0x0018u://LD ST, Vx
        {
            uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;
            chip8->soundTimer =  chip8->V[vIndex];
            break;
        }
        case 0x001Eu:// ADD I, Vx
        {
            uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;
            
            chip8->index += chip8->V[vIndex];
            break;
        }
        case 0x0029: // LD F, Vx
        {
            uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;
            uint8_t digit = chip8->V[vIndex];

            chip8->index = FONTSET_START_ADDRESS + (5* digit);
            break;
        }
        case 0x0033u:// LD B, Vx
        {
            uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;
            uint8_t num = chip8->V[vIndex];

            uint8_t ones = num%10;
            uint8_t tens = (num/10)%10;
            uint8_t hundreds = num/100;


            chip8->memory[chip8->index] = hundreds;
            chip8->memory[chip8->index + 1] = tens;
            chip8->memory[chip8->index + 2] = ones;
            break;
        }
        case 0x0055: //LD [I], Vx
        {
            uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;
            for(int i = 0; i <= vIndex; ++i)
            {
                chip8->memory[chip8->index + i] = chip8->V[i];
            }
            break;
        }
        case 0x0065: //LD Vx, [I]
        {
            uint8_t vIndex = (chip8->opcode & 0x0F00u) >> 8u;
            for(int i = 0; i <= vIndex; ++i)
            {
                chip8->V[i] = chip8->memory[chip8->index + i];
            }
            break;
        }
        default:
            break;
        }
    }
    default:
        break;
    }

}