#include "chip.hpp"
#include <cstdint>
#include <fstream>
#include <chrono>
#include <random>
#include <stdio.h>
#include <string.h>
#include <iostream>

// starting addres is 0x200 since 0x000 to 0x1FF is reserved 
const unsigned int START_ADDRESS = 0x200;

const unsigned int FONTSET_SIZE = 80;
const unsigned int FONTSET_START_ADDRESS = 0x50;
// the font set when translated to binary makes a lot more sense
// 1 is on and 0 is off the representation of 1s looks like the character
uint8_t fontset[FONTSET_SIZE] =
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

// constructor
Chip8::Chip8()
	: randGen(std::chrono::system_clock::now().time_since_epoch().count())
{
	// Initialize PC
	pc = START_ADDRESS;

	// load character set
	for (unsigned int i = 0; i < FONTSET_SIZE; i++)
	{            
		memory[FONTSET_START_ADDRESS + i] = fontset[i];
	}    

	// Initialize RNG
	randByte = std::uniform_int_distribution<uint8_t>(0, 255U);
	
	// Set up function pointer table
	table[0x0] = &Chip8::Table0;
	table[0x1] = &Chip8::OP_1nnn;
	table[0x2] = &Chip8::OP_2nnn;
	table[0x3] = &Chip8::OP_3xkk;
	table[0x4] = &Chip8::OP_4xkk;
	table[0x5] = &Chip8::OP_5xy0;
	table[0x6] = &Chip8::OP_6xkk;
	table[0x7] = &Chip8::OP_7xkk;
	table[0x8] = &Chip8::Table8;
	table[0x9] = &Chip8::OP_9xy0;
	table[0xA] = &Chip8::OP_Annn;
	table[0xB] = &Chip8::OP_Bnnn;
	table[0xC] = &Chip8::OP_Cxkk;
	table[0xD] = &Chip8::OP_Dxyn;
	table[0xE] = &Chip8::TableE;
	table[0xF] = &Chip8::TableF;

	for (size_t i = 0; i <= 0xE; i++)
	{
		table0[i] = &Chip8::OP_NULL;
		table8[i] = &Chip8::OP_NULL;
		tableE[i] = &Chip8::OP_NULL;
	}

	table0[0x0] = &Chip8::OP_00E0;
	table0[0xE] = &Chip8::OP_00EE;

	table8[0x0] = &Chip8::OP_8xy0;
	table8[0x1] = &Chip8::OP_8xy1;
	table8[0x2] = &Chip8::OP_8xy2;
	table8[0x3] = &Chip8::OP_8xy3;
	table8[0x4] = &Chip8::OP_8xy4;
	table8[0x5] = &Chip8::OP_8xy5;
	table8[0x6] = &Chip8::OP_8xy6;
	table8[0x7] = &Chip8::OP_8xy7;
	table8[0xE] = &Chip8::OP_8xyE;

	tableE[0x1] = &Chip8::OP_ExA1;
	tableE[0xE] = &Chip8::OP_Ex9E;

	for (size_t i = 0; i <= 0x65; i++)
	{
		tableF[i] = &Chip8::OP_NULL;
	}

	tableF[0x07] = &Chip8::OP_Fx07;
	tableF[0x0A] = &Chip8::OP_Fx0A;
	tableF[0x15] = &Chip8::OP_Fx15;
	tableF[0x18] = &Chip8::OP_Fx18;
	tableF[0x1E] = &Chip8::OP_Fx1E;
	tableF[0x29] = &Chip8::OP_Fx29;
	tableF[0x33] = &Chip8::OP_Fx33;
	tableF[0x55] = &Chip8::OP_Fx55;
	tableF[0x65] = &Chip8::OP_Fx65;
}

void Chip8::Table0()
{
	((*this).*(table0[opcode & 0x000Fu]))();
}

void Chip8::Table8()
{
	((*this).*(table8[opcode & 0x000Fu]))();
}

void Chip8::TableE()
{
	((*this).*(tableE[opcode & 0x000Fu]))();
}

void Chip8::TableF()
{
	((*this).*(tableF[opcode & 0x00FFu]))();
}

void Chip8::OP_NULL()
{}

typedef void (Chip8::*Chip8Func)();
Chip8Func table[0xF + 1];
Chip8Func table0[0xE + 1];
Chip8Func table8[0xE + 1];
Chip8Func tableE[0xE + 1];
Chip8Func tableF[0x65 + 1];

std::default_random_engine randGen;
std::uniform_int_distribution<uint8_t> randByte;

void Chip8::LoadROM(char const* filename)
{
	// Open the file as a stream of binary and move the file pointer to the end
    // going to end is what ate does
	std::ifstream file(filename, std::ios::binary | std::ios::ate);

	if (file.is_open())
	{
		// Get size of file and allocate a buffer to hold the contents
        // tellg reads current position
		std::streampos size = file.tellg();
		char* buffer = new char[size];

		// Go back to the beginning of the file and fill the buffer
		file.seekg(0, std::ios::beg);
		file.read(buffer, size);
		file.close();

		// Load the ROM contents into the Chip8's memory, starting at 0x200
		for (long i = 0; i < size; ++i)
		{
			memory[START_ADDRESS + i] = buffer[i];
		}

		// Free the buffer
		delete[] buffer;
	}
}

void Chip8::OP_00E0()
{
	// CLS
    // clear function CLS set all of screen to 0
    memset(screen, 0, sizeof(screen));
}

void Chip8::OP_00EE()
{	
	// RET return from subroutine function stack pointer -1 and move pc to top of stack
	--sp; 
	pc = stack[sp];
}

void Chip8::OP_1nnn()
{
	// JP addr
	// jump to location 0x1nnn
	// u means unsigned 
	uint16_t address = opcode & 0x0FFFu;

	pc = address;
}

void Chip8::OP_2nnn()
{
	// CALL addr
	// call function remember old pc and go to called one
	uint16_t address = opcode & 0x0FFFu;

	stack[sp] = pc;
	++sp;
	pc = address;
}

void Chip8::OP_3xkk()
{
	// SE Vx, byte
	// skip next instruction if Vx = kk
	// registers are labeled V0 to VF
	// we are shifting 8 bits to the right in order to have 0x000F
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t byte = opcode & 0x00FFu;

	if (registers[Vx] == byte)
	{
		pc += 2;
	}

}

void Chip8::OP_4xkk()
{
	// SNE Vx, Byte
	// skip next instruction if Vx != kk

	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t byte = opcode & 0x00FFu;

	if(registers[Vx] != byte)
	{
		pc += 2;
	}
}

void Chip8::OP_5xy0()
{
	// SE Vx, Vy
	// skip next instruction if Vx = Vy

	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t Vy = (opcode & 0x00F0u) >> 4u;

	if(registers[Vx] == registers[Vy])
	{
		pc += 2;
	}
}

void Chip8::OP_6xkk()
{
	// LD Vx, byte
	// set Vx = kk

	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t byte = opcode & 0x00FFu;

	registers[Vx] = byte;
}

void Chip8::OP_7xkk()
{
	// ADD Vx, byte
	// set Vx = Vx + kk
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t byte = opcode & 0x00FFu;

	registers[Vx] += byte;
}

void Chip8::OP_8xy0()
{
	// LD Vx, Vy
	// set Vx = Vy
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t Vy = (opcode & 0x00F0u) >> 4u;

	registers[Vx] = registers[Vy];
}

void Chip8::OP_8xy1()
{
	// OR Vx, Vy
	// set Vx = Vx OR Vy
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t Vy = (opcode & 0x00F0u) >> 4u;

	registers[Vx] |= registers[Vy];
}

void Chip8::OP_8xy2()
{
	// AND Vx, VY
	// set Vx = Vx OR Vy
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t Vy = (opcode & 0x00F0u) >> 4u;

	registers[Vx] &= registers[Vy];
}

void Chip8::OP_8xy3()
{
	// XOR Vx, Vy
	// set Vx = Vx XOR Vy
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t Vy = (opcode & 0x00F0u) >> 4u;

	registers[Vx] ^= registers[Vy];
}

void Chip8::OP_8xy4()
{
	// ADD Vx, Vy
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t Vy = (opcode & 0x00F0u) >> 4u;

	// 16 bit to account for overflow
	uint16_t sum = registers[Vx] + registers[Vy];
	if (sum > 255u)
	{
		// using register VF as overflow flag 
		registers[0xF] = 1;
	}
	else
	{
		registers[0xF] = 0;
	}
	
	// Vx = Vx + Vy
	registers[Vx] = sum & 0x00FFu;

}

void Chip8::OP_8xy5()
{
	// SUB Vx, Vy
	// subtract Vx and Vy 
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t Vy = (opcode & 0x00F0u) >> 4u;

	// Vf = NOT borrow
	if (registers[Vx] > registers[Vy])
	{
		registers[0xF] = 1;
	}
	else 
	{
		registers[0xF] = 0;
	}
	registers[Vx] = registers[Vx] - registers[Vy];
}

void Chip8::OP_8xy6()
{
	// SHR Vx
	// shift Vx right, save LSB in VF
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;

	registers[0xF] = (registers[Vx] & 0x1u);

	registers[Vx] >>= 1;
}

void Chip8::OP_8xy7()
{
	// SUBN Vx, Vy
	// Vx = Vy - Vx
	// VF = NOT borrow
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t Vy = (opcode & 0x00F0u) >> 4u;

	if (registers[Vy] > registers[Vx])
	{
		registers[0xF] = 1;
	}
	else
	{
		registers[0xF] = 0;
	}

	registers[Vx] = registers[Vy] - registers[Vx];
}

void Chip8::OP_8xyE()
{
	// SHL Vx, {, Vy}
	// Shift Left
	// Save MSB in VF
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;

	registers[0xF] = (registers[Vx] & 0x80u) >> 7u;

	registers[Vx] <<= 1;

}

void Chip8::OP_9xy0()
{
	// SNE Vx, Vy
	// skip if Vx != Vy
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t Vy = (opcode & 0x00F0u) >> 4u;

	if (registers[Vx] != registers[Vy])
	{
		pc += 2;	
	}
}

void Chip8::OP_Annn()
{
	// LD I, addr
	// jump to location nnn + V0
	uint16_t address = (opcode & 0x0FFF);

	index_register = address;
}

void Chip8::OP_Bnnn()
{
	// JP V0, addr
	// jump to location nnn + V0
	uint16_t address = (opcode & 0x0FFF);

	pc = address + registers[0];
}

void Chip8::OP_Cxkk()
{
	// RND Vx, byte
	// set Vx = random byte AND kk
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t byte = opcode & 0x00FFu;
	registers[Vx] = randByte(randGen) & byte;
}

void Chip8::OP_Dxyn()
{
	// DRW Vx, Vy, nibble
	// Display n-byte sprite starting at memory location I
	// At (Vx, Vy), set VF = collision
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t Vy = (opcode & 0x00F0u) >> 4u;
	uint8_t height = opcode & 0x000F;

	uint8_t x_position = registers[Vx] % SCREEN_WIDTH;
	uint8_t y_position = registers[Vy] % SCREEN_HEIGHT;

	registers[0xF] = 0;

	for (unsigned int row = 0; row < height; row++)
	{
		uint8_t sprite_byte = memory[index_register + row];
		
		// column represents the bits 0-7 of the sprite_byte
		for (unsigned int column = 0; column < 8; column++)
		{
			// shifts the bit (in this case the pixel column times to the right)
			// & to make sure if sprite_byte off nothing happens
			uint8_t sprite_pixel = sprite_byte & (0x80u >> column);

			// compute vertical offset (y_position + row) * SCREEN_WIDTH
			// screen is 2D but screen array is 1D, so to skip over pixels have to multiply by SCREEN_WIDTH since each row has SCREEN WIDTH pixels
			// horizontal offset (x_position + column)
			// add to together and now we have pointer to specific screen pixel
			uint32_t* screen_pixel = &screen[(y_position + row) * SCREEN_WIDTH + (x_position + column)];
			
			if (sprite_pixel)
			{
				// if screen already displaying something and now sprite pixel on then there is collision
				if(*screen_pixel == 0xFFFFFFFF)
				{
					registers[0xF] = 1;
				}

				// XOR with sprite pixel 
				*screen_pixel ^= 0xFFFFFFFF;
			}
		}

	}

}

void Chip8::OP_Ex9E()
{
	// SKP Vx
	// Skip next instruction if key with the value of Vx is pressed
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;

	uint8_t key = registers[Vx];

	if (keypad[key])
	{
		pc += 2;
	}
}

void Chip8::OP_ExA1()
{
	// SKNP Vx
	// Skip next instruction if key with value of Vx is not pressed
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;

	uint8_t key = registers[Vx];

	if (!keypad[key])
	{
		pc += 2;
	}
}

void Chip8::OP_Fx07()
{
	// LD Vx, DT
	// Set Vx = delay timer value
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;

	registers[Vx] = delay_timer;
}

void Chip8::OP_Fx0A()
{
	// LD Vx, K
	// Wait for a key press, store the value of the key in Vx.
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;

	if (keypad[0])
	{
		registers[Vx] = 0;
	}
	else if (keypad[1])
	{
		registers[Vx] = 1;
	}
	else if (keypad[2])
	{
		registers[Vx] = 2;
	}
	else if (keypad[3])
	{
		registers[Vx] = 3;
	}
	else if (keypad[4])
	{
		registers[Vx] = 4;
	}
	else if (keypad[5])
	{
		registers[Vx] = 5;
	}
	else if (keypad[6])
	{
		registers[Vx] = 6;
	}
	else if (keypad[7])
	{
		registers[Vx] = 7;
	}
	else if (keypad[8])
	{
		registers[Vx] = 8;
	}
	else if (keypad[9])
	{
		registers[Vx] = 9;
	}
	else if (keypad[10])
	{
		registers[Vx] = 10;
	}
	else if (keypad[11])
	{
		registers[Vx] = 11;
	}
	else if (keypad[12])
	{
		registers[Vx] = 12;
	}
	else if (keypad[13])
	{
		registers[Vx] = 13;
	}
	else if (keypad[14])
	{
		registers[Vx] = 14;
	}
	else if (keypad[15])
	{
		registers[Vx] = 15;
	}
	else
	{
		pc -= 2;
	}
}

void Chip8::OP_Fx15()
{
	// LD DT, Vx
	// Set delay timer = Vx
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;

	delay_timer = registers[Vx];
}

void Chip8::OP_Fx18()
{
	// LD ST, Vx
	// Set sound timer = Vx
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;

	sound_timer = registers[Vx];
}

void Chip8::OP_Fx1E()
{
	// ADD I, Vx
	// Set I = I + Vx
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;

	index_register = index_register + registers[Vx];
}

void Chip8::OP_Fx29()
{
	// LD F, Vx
	// Set I = location of sprite for digit Vx
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;

	// sprite data starts at start address, each character sprite 5 bytes long so use in offset based on the value of Vx
	index_register = FONTSET_START_ADDRESS + (registers[Vx] * 5);
}

void Chip8::OP_Fx33()
{
	// LD B, Vx
	// Store BCD representation of Vx in memory locations I, I+1, and I+2
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	
	uint8_t ones_digit = registers[Vx] % 10;
	memory[index_register + 2] = ones_digit;

	uint8_t tens_digit = registers[Vx] / 10 % 10;
	memory[index_register + 1] = tens_digit;

	uint8_t hundreds_digit = registers[Vx] / 100;
	memory[index_register] = hundreds_digit;
}

void Chip8::OP_Fx55()
{
	// LD [I], Vx
	// Store registers V0 through Vx in memory starting at location I
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;

	for(int i = 0; i <= Vx; i++)
	{
		memory[index_register + i] = registers[i];
	}
}

void Chip8::OP_Fx65()
{
	// LD Vx, [I]
	// Read registers V0 through Vx from memory starting at location I
	uint8_t Vx = (opcode & 0x0F00u) >> 8u;

	for(int i = 0; i <= Vx; i++)
	{
		registers[i] = memory[index_register + i];
	}
}


void Chip8::FetchDecodeExecute()
{
	opcode = (memory[pc] << 8u) | memory[pc + 1];

	pc += 2;

	((*this).*(table[(opcode & 0xF000u) >> 12u]))();

	// Decrement the delay timer if it's been set
	if (delay_timer > 0)
	{
		--delay_timer;
	}

	// Decrement the sound timer if it's been set
	if (sound_timer > 0)
	{
		--sound_timer;
	}
}
