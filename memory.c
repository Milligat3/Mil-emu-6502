#include <stdint.h>
#include <stdio.h>

#include "memory.h"
#include "socalledppu.h"

#define MEM_SIZE 0x10000
uint8_t prg_rom[4][0x4000];
uint8_t prg_bank_select = 0;

uint8_t memory[MEM_SIZE];

void init_mem(void)
{
	// memset(memory, 0, MEM_SIZE);
	write_mem(0xFFFA, 0x00);
	write_mem(0xFFFB, 0x80);
	write_mem(0xFFFC, 0x00);
	write_mem(0xFFFD, 0x80);
	write_mem(0xFFFE, 0x00);
	write_mem(0xFFFF, 0x80);
}


int load_bin(char* filename)
{
	FILE* binary = fopen(filename, "rb");
	fseek(binary, 0, SEEK_END);
	long f_size = ftell(binary);
	fseek(binary, 0, SEEK_SET);
	
	for(int i = 0; i < 4; i++)
	{
		fread(prg_rom[i], 1, 0x4000, binary);
	}
	
	fclose(binary);
	printf("Loaded %ld bytes at $%04X\n", f_size, PROG_START);
	return 1;
}

void write_mem(uint16_t addr, uint8_t val)
{
	if(addr == 0x2001 && !PPU.was_triggered)
	{
		PPU.is_ready = val;
		return;
	}
	// if(addr > 0x1FF && addr < 0x600)
	// 	printf("%04X Tried to write %02X\n", addr, val);
	if(addr >= 0x8000)
	{
		uint8_t bank = prg_bank_select;
		prg_rom[bank][addr & 0x3FFF] = val;
		// uint8_t bank = prg_bank_select;
		// if(addr >= 0xC000) bank = 0;
		// prg_rom[bank][addr & 0x3FFF] = val;
		return;
	}
	// if(addr < 0x2000)
	// 	memory[addr] = val;
	memory[addr] = val;
}

uint8_t read_mem(uint16_t addr)
{
	if(addr >= 0x8000)
	{
		uint8_t bank = prg_bank_select;
		if(addr >= 0xC000) bank = 0;
		return prg_rom[bank][addr & 0x3FFF];
	}
	return memory[addr];
}


