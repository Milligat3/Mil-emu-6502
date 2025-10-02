#pragma once
#include <stdint.h>

#define MEM_SIZE 0x10000
#define PROG_START 0x8000

extern uint8_t prg_rom[4][0x4000];
extern uint8_t prg_bank_select;

extern uint8_t memory[MEM_SIZE];

void init_mem(void);

int load_bin(char* filename);

void write_mem(uint16_t addr, uint8_t val);

uint8_t read_mem(uint16_t addr);

